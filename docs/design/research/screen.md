## AnitaMate touch-screen UI: map and redesign options

This was read-only. I changed nothing in either repo. My only scratch files are the dump script `/private/tmp/claude-501/s/319674302753/scratchpad/research/dump_eez.py` and its output, `/private/tmp/claude-501/s/319674302753/scratchpad/research/tree.txt`, which holds the full widget tree of every screen with its bindings and events. Repo root: `/Users/razvanmac/Repositories/Personal/anitamate` (clean tree, HEAD 9851a82). I did not run the simulator, because it writes state under `sim_data/`.

### 0. How the UI is built (this decides everything)
- The EEZ project `eez-ui/gaggimate.eez-project` (1.1 MB JSON) has **`flowSupport: true`**, LVGL 8.4.0, 480x480, `circularDisplay: true`, 16 bpp. It is not "plain generated C".
- `src/display/ui/default/eez/ui.c` embeds `const uint8_t assets[24504]`, which is EEZ Flow bytecode. Every live binding in `screens.c` is `evalIntegerProperty/evalBooleanProperty(flowState, componentIndex, propertyIndex, ...)`, an index into that blob. Widgets are stored positionally: `((lv_obj_t **)&objects)[startWidgetIndex + n]`.
- **Consequence:** any structural hand edit of `screens.c` (add, remove or reorder widgets, change an expression) gets out of sync with the blob and the `objects_t` layout. EEZ evaluation failures abort the flow (a comment at `DefaultUI.cpp:367` says so). Only cosmetic edits (colors, positions, fonts) are safe by hand.
- Global flow variables (`eez/vars.h`): `scale_weight_current, grind_weight_target, grind_time_target, system, preview_profile, selected_profile, boiler, ui_flags, brew_process_info, warnings, set_dose_available, set_dose_state`.
  - Their struct fields are defined in `eez/structs.h`: SystemStatus, ProfileInfo, Boiler, UIFlags, BrewProcess, Warnings.
- `DefaultUI.cpp` fills these each render with `eez::flow::setGlobalVariable`. `eez/actions.cpp` is hand-written glue (EEZ only generates `actions.h`). It forwards events to `controller` / `controller.getUI()`.
- Generated files get reformatted. `scripts/format.sh` tries to exclude `./src/display/ui/**`, but `find src` yields paths without `./`, so the exclude never matches and EEZ files are clang-formatted. Any regeneration would produce a large whitespace diff.
- Precedent: the latest logo change (commit 2a492e3) edited the image bytes in both `eez-ui/gaggimate.eez-project` and `eez/images/ui_image_logo.c`, with no EEZ regeneration.

### 1. Screens (`eez/screens.h` ScreensEnum; full tree in `tree.txt`)
| ID | Screen | Purpose and main widgets | Live bindings |
|---|---|---|---|
| 1 | StandbyScreen | Logo image (392x53), touch icon, clock, wifi/bt/update icons, error label | `system.time`, `system.error`, `system.error_label`, `system.wifi/bluetooth/update_available`. Tap anywhere calls `action_on_wakeup` (Brew screen + MODE_BREW). |
| 2 | BrewScreen | dials widget; title "Brew"/"Adjust Profile"; start imgbutton (short click = brew, long press = flush, released on pointer lift, GM-201); weight/mode switch; Smart Dose cup/portafilter/manual icons; selected profile name with select/settings buttons; Adjust mode: temp, time or weight plus/minus, remove volumetric, save / accept / save-as-new; warnings row; confirm dialog ("The following warnings are currently active" + back/ignore) | `ui_flags.brew_adjustments`, `system.volumetric_available`, `system.bluetooth_scales`, `scale_weight_current`, `set_dose_state/available`, `selected_profile.*`, `boiler.target_temperature`, `ui_flags.brew_confirm_visible`, `warnings.labels` |
| 3 | StatusScreen (brew in progress) | **progressView:** pause/check buttons, phase type and name, current duration, target time or weight, target temp, phase progress, brewBar. **chartView (when `ui_flags.chart_mode`):** elapsed time, phase, `shot_chart` lv_chart (drawn by DefaultUI, GM-254), legend temp/pressure/flow/weight, pause/check | `brew_process_info.*` (phase_type, phase_name, elapsed_time, elapsed_percentage, is_complete, current_volume, profile_time, profile_target_weight, boiler_target_temperature), `boiler.current_temperature` |
| 4 | MenuScreenNew | 4-5 round 120x120 buttons (Brew, Steam, Water hidden when dual boiler, Grind hidden without grind, Settings/Info); DefaultUI repositions them on a circle (radius 135); status icons; info button; standby button; warnings | `system.dual_boiler`, `system.grind_available`, status flags |
| 5 | SteamScreen | "Steam" title, temp with plus/minus, steam toggle | `boiler.target_temperature`, `ui_flags.steam_active`, `system.dual_boiler`, `ui_flags.active` |
| 6 | WaterScreen | "Water" title, temp with plus/minus, start/stop | `boiler.target_temperature`, `ui_flags.active` |
| 7 | GrindScreen | "Grind" title, start/stop, mode switch (time or weight, long press = tare), target weight or time with plus/minus | `ui_flags.grind_active/grind_volumetric`, `grind_weight_target`, `grind_time_target`, `scale_weight_current` |
| 8 | InfoScreen | Versions (display and controller), SSID/IP, QR code (`updateAccessQrCode`: WIFI: join string in AP mode, otherwise `http://ip/`), "Open WebUI"/"Join WiFi" | `system.display_version/controller_version/network/ip/wifi/ap_active` |
| 9 | NewProfileScreen | Profile carousel: name; simple preview (temp, time or weight, phases, steps) or pro `profile_chart`; SD-card profile image (PSRAM-loaded by the profile task); i/x detail toggle; prev/next; select. `listView` holds static placeholder rows ("Soup Pro Beta"), apparently a mock-up. | `preview_profile.*`, `ui_flags.has_prev/next_profile`, `ui_flags.profile_details_visible` |
| 10 | WelcomeScreen | First-run: "Welcome to" + logo, setup QR, continue button, error label | `system.error`, `system.error_label` |

User widgets:
- **`dials`**: present on every screen except Standby and Welcome. It has a `minimal` property: false on Brew/Steam/Water/Grind, `ui_flags.chart_mode` on Status, true on Menu/Info/Profile.
- **`warnings`**: icons for steam switch, scale lost, scale battery, flush, water low, temp unstable, clean pending. Each binds `warnings.xWarn/xError`; the error state uses `checkedState`.

How `DefaultUI.cpp` drives the screens:
- **Screen switching:** `changeScreen()` sets `targetScreen`. `handleScreenChange()` calls `eez_flow_set_screen(...)` with no animation. It waits while a screen-load animation is running (crash guard), re-applies the gauge setpoint style and animates tick length (long 25 px vs short 10 px on Menu/Info/Profile/chart-mode Status).
- **Render loop:** a FreeRTOS task on core 1 runs every 25 ms. Re-render every 100 ms when active, 2500 ms when idle, or when dirty. `loop()` then runs `applyTheme` → `updateState/SystemStatus/Warnings/ProfileInfo/Boiler/BrewProcess/ShotChart` → `handleScreenChange` → `ui_tick` → `lv_task_handler`. `loopProfiles` runs on core 0 and loads favourites and images from SD.
- **Event to screen:**
  - `controller:mode:change` → `screenForMode` (Brew/Grind/Steam/Water/Standby)
  - `controller:brew:start` → Status
  - `controller:brew:clear` → Brew
  - `controller:brew:confirm` → Brew + confirm overlay
  - `controller:error`, `protocol:mismatch`, `ota:update:start/end`, `autotune:start/result` → Standby
  - `isErrorState()` → Standby on every render
- **Standby:** dims to the standby brightness after a timeout. Main brightness comes back when leaving standby.
- **Errors:** `Controller::getSystemStateMessage()` (`src/display/core/Controller.cpp:787`) returns "Temperature error, restart..." for SYSTEM_ERROR + ERROR_CODE_RUNAWAY. It also returns "Version mismatch, update display/controller", "Waiting for controller...", "Updating...", "Autotuning...". These appear as `system.error_label` on Standby/Welcome.
- **Gestures** (`action_on_screen_swipe`): swipe up opens the Menu; swipe left/right on the profile screen means next/previous.
- **Click areas:** `action_on_screen_load` enlarges touch areas (`lv_obj_set_ext_click_area`) and suppresses the meters' native ticks.

Coupling outside the UI is very small:
- `Controller.h:19/102/248` holds a `DefaultUI*`. `Controller.cpp` calls `ui->init()` and `ui->isBrewConfirmVisible()`.
- `WebUIPlugin.cpp:1012` calls `isTaskHealthy()`.
- `sim/main.cpp:51-71` calls `loop()` and `loopProfiles()`.
- `ScreensEnum` / `objects` are not used anywhere outside `src/display/ui/default/`.

### 2. Theming today
- **Themes:** `theme_colors[3][9]` in `screens.c:9068`. Themes are Dark, Light and AmoledDark. Color slots are 0 NiceWhite (text), 1 Dark (bg), 2 Progress #1ffba3, 3 SemiDark, 4 Heating, 5 Ticks #ebebeb, 6 Temperature #f62c2c, 7 Pressure #2ca4f6/#2a92f6, 8 Warning #fbbe23. Light swaps slots 0 and 1.
  - The palette is also stored in the project JSON (`themes`), and the theme names and RGB565 colors also appear inside the `assets` blob.
  - `change_color_theme()` re-applies colors object by object, in a long generated function.
  - `DefaultUI::applyTheme()` maps `settings.getThemeMode()` (0 Dark, 1 Light; AMOLED panels force AmoledDark) to `eez_flow_set_theme(name)`. Chart colors are `SHOT_THEME_COLORS` / `PROFILE_COLORS` in `DefaultUI.cpp:72-84`.
- **Styles:** `styles.c` has only 3 styles (text, image recolor, screen bg), all from `theme_colors[selected][0/1]`. The LVGL default theme is initialised blue/red, light (`create_screens`).
- **Fonts compiled in:** `lv_conf.h:362-383` enables Montserrat 14, 16, 18, 20, 24 and 34. The default font is montserrat_14. The custom font is `ui_font_montserrat_symbol` (Montserrat Medium 16, 4 bpp, ASCII plus ° Ø ↑).
  - Measured flash from the `.pio/build/display/firmware.elf` symbols: m34 52 KB, m24 28.5 KB, m20 21.6 KB, m18 18.8 KB, m16 15.7 KB, m14 13.5 KB, symbol 8.8 KB. That is about 160 KB in total.
  - `LV_USE_FONT_COMPRESSED 0`, `LV_FONT_FMT_TXT_LARGE 0`, `LV_USE_TINY_TTF 0`, `LV_USE_FREETYPE 0`.
- **Images:** 46 bitmaps, mostly 4 bpp alpha-only icons recolored by theme (1.6 KB at 40x40). The 32-bit ones are about 4.8 KB each. The logo is 20.8 KB. Total image maps are about 127 KB. The flow assets blob is 24.5 KB.
- **Adding fonts:** convert a TTF with `lv_font_conv` (npm, v1.5.3, CLI `lv_font_conv`; not installed locally). Example: `lv_font_conv --font Fraunces.ttf --size 120 --bpp 4 -r 0x30-0x39,0x2E,0xB0 --format lvgl -o font_numerals_120.c`. Add the .c under the UI folder and `LV_FONT_DECLARE` it (or use `LV_FONT_CUSTOM_DECLARE` in `lv_conf.h`). In EEZ it would be a project font (JSON `fonts[]` with an embedded TTF) followed by regeneration.
  - Crema's fonts are available at `/Users/razvanmac/Repositories/Crema/crema/assets/fonts/` (FrauncesSoft-Regular for serif numerals, Nunito Medium/SemiBold/Bold for labels).
  - Crema palette (`/Users/razvanmac/Repositories/Crema/crema/src/theme/tokens.json`): linen #f1ebe3, porcelain #fbf8f3, ink #2b211c, roast #5b4a40, haze #9a8d82, caramel #a77b55, mist #e7ded3, cream #f6ede2, creamSoft #dccbb7, good #6c7c5f, warn #b0864c, bad #a3584a.
- **Flash budget:**
  - `firmware.bin` is 3,990,736 B. The app slot is 0x640000 = 6,553,600 B (`default_16MB.csv`, 16 MB flash), so about 61% used and about 2.5 MB free.
  - A digits-only serif at about 120 px, 4 bpp, is roughly 30-60 KB (my estimate, not measured).
  - Full-ASCII Nunito at 18 and 24 px is roughly 15-30 KB each.
  - Removing Montserrat 34/24/20 after migrating would get back about 100 KB.
  - Fonts are not a constraint.

### 3. The side arc indicators today
- **Where:** the `dials` user widget, `create_user_widget_dials` / `tick_user_widget_dials` at `screens.c:6988-7480`. It is three `lv_meter`s, each 500x500 (bigger than the 480 panel) and centred:
  - **tempGauge (left arc):** range 0-160 °C, sweep 120° starting at 120° (LVGL angles), 25 ticks.
  - **pressureGauge (right arc):** range reversed 160→0 (that is 0-16.0 bar × 10), sweep 120° starting at 300°, 25 ticks.
  - **tempGaugeFull:** 300° sweep, 62 ticks, used when there is no pressure sensor (`hiddenFlag=system.pressure_available`).
- **Bindings, per meter:**
  - SCALE_LINES indicator, end value = `boiler.current_temperature` / `boiler.current_pressure*10`. This lights ticks up to the current value in theme color 6 (temp) or 7 (pressure).
  - Two NEEDLE_IMG indicators at the setpoint (`boiler.target_temperature` / `boiler.target_pressure*10`): `img_indicator_small` (outside marker, pivot -233) and `img_indicator_small_inside` (pivot -195).
  - Labels `tempText` / `pressureText` ("93 °C", "9.0 bar") at the top, plus thermometer and tachometer icons at the bottom. These are hidden when `minimal`.
  - The tempIcon state reflects `ui_flags.temperature_stable` / `heating_flash`.
  - **Weight is not shown on the arcs.** It only appears as text: `weightLabel`, the chart legend and `processVolume`.
- **Custom drawing:** `action_on_meter_draw` (`actions.cpp:113-197`) repaints the ticks as rounded pills or dots on DRAW_POST. `suppressMeterTicks` stashes the tick count in `tick_major_nth` and zeroes `tick_cnt`, so LVGL does not draw its own ticks.
  - `DefaultUI::setGaugeTickLength` / `animateGaugeTicks` morph the tick length 25↔10 over 300 ms, ease-out.
- **"indicators visibility to outside position":** logged at `Controller.cpp:243-249`. AMOLED panels get `gaugeSetpointsInside = true`; LilyGo/Waveshare LCDs get `false`. `DefaultUI::applyGaugeSetpointVisibility` (`DefaultUI.cpp:36`) then sets the opacity of the inside or outside needle image. It is chosen by panel type, not by a user setting.

### 4. Redesign paths
**(a) Edit the EEZ project and regenerate.**
- EEZ Studio (an Electron GUI) is not installed: nothing in /Applications, no `eez` binary, nothing in any node_modules.
- The npm package `eez-studio` (0.0.67) has no `bin`; it is the dashboard runtime (checked with `npm view`).
- I found no verified headless or CLI build. Upstream may have a command-line build in newer releases; that is **unverified**.
- So every structural change needs a human or GUI session in EEZ Studio. The agent can only edit the JSON blind (1.1 MB, and positions like "1769,0" come from flex layouts) and cannot rebuild the `assets` blob.
- Extra costs:
  - The flow runtime cost stays.
  - Every screen must keep the 500 px meter-based dials.
  - Expression mistakes only show up at runtime as flow aborts.
  - Upstream GaggiMate syncs touch `eez/*` and the project JSON, so conflicts on a 9k-line generated file are near-certain.
- Verdict: fine only for a palette swap, not for the Meraki-style redesign.

**(b) Hand-written LVGL C++ UI that replaces EEZ.**
- Full control over the elements the redesign needs:
  - thin AA arcs via `lv_arc` (enabled) or custom `lv_draw_arc` in one DRAW_MAIN callback
  - setpoint dots
  - big serif numerals
  - translucent cream petals, best as pre-rendered alpha images rather than per-frame opacity blending
  - an `lv_anim` motion system
- No assets blob, compile-time type safety, and agent-friendly iteration in the sim.
- Cost:
  - about 10 screens plus overlays
  - porting the `update*()` data mapping to a plain C++ view-model
  - re-creating the shot chart and profile chart hosts (the drawing code in `DefaultUI.cpp:1060-1435` is already hand-written LVGL and can be reused)
  - the confirm dialog, QR codes (`LV_USE_QRCODE 1`), warnings and Smart Dose blink
- Rough size is 2.5-4k lines.

**(c) Hybrid: keep EEZ screens, add hand-written overlays.**
- Set the EEZ `dials` hidden and draw persistent side arcs on `lv_layer_top()`. The arcs would survive screen changes, which gives the Meraki-style continuity, and remain non-clickable.
- Re-skin the colors via `theme_colors` and the styles.
- Cheap first step, but EEZ layouts (icon rows, plus/minus buttons, labels) stay, and those are exactly what the owner dislikes. Two UI systems would have to be kept in sync.

**Recommendation: (b), staged and using (c)'s layer-top trick for the arcs.**
1. Add `src/display/ui/anita/`:
   - `AnitaUI.{h,cpp}`: the same public surface Controller/sim/WebUI use (`init, loop, loopProfiles, changeScreen, markDirty, setBrewConfirmVisible, isBrewConfirmVisible, isTaskHealthy, getCurrentScreen, onTouchFlushStart, profile nav`). Keep the event subscriptions and `update*` logic from `DefaultUI.cpp`, but feed a `ViewModel` struct instead of EEZ globals.
   - `theme.{h,cpp}`: latte/Meraki tokens such as bg porcelain/linen, ink, caramel/rust accent, mist track; one `lv_style_t` set; optional dark variant.
   - `fonts/`: Fraunces numerals and Nunito labels from lv_font_conv.
   - `widgets/SideArcs.{h,cpp}`: left temp and right pressure, about 4-6 px thin, no labels, setpoint dot. Optional weight or progress ring. Breathing pulse while heating, replacing `heating_flash`.
   - `screens/{Standby,Brew,Shot,Menu,Steam,Water,Grind,Profiles,Info,Welcome}Screen.cpp`.
   - `actions.cpp`: the current `eez/actions.cpp` logic, unchanged in behavior.
2. Switch the implementation in `Controller.h/.cpp` and `sim/main.cpp`. Make the UI type an alias or interface (`#ifdef ANITA_UI` or a small `UI` base class) so both UIs build in `display-sim` for side-by-side screenshots. Then make AnitaUI the default and remove `ui/default/eez`, `eez-ui/` and the Montserrat sizes no longer used.
3. Add `src/display/ui/default/` and `eez-ui/` to `.upstream-ignore` once deleted, so `scripts/upstream-sync.sh` stops applying upstream EEZ diffs. Upstream behavior changes in `DefaultUI.cpp`/`actions.cpp` then have to be ported by hand; the sync report flags those paths.

**Risks:**
- Feature parity. Checklist: brew confirm overlay, hold-to-flush release, Smart Dose states and blink, volumetric tare on long press, dual-boiler steam and water toggles, grind time/weight, AP-mode QR, first-run welcome, OTA/autotune/error forcing to Standby, standby dimming, AMOLED panel variant, profile SD images, chart mode.
- The screen-load-animation crash guard (`DefaultUI.cpp:683-690`) must be kept.
- UI thread safety: `profilesMutex`, `imageMutex`, process lock (GM-147).
- Software-render cost of large translucent areas on the LilyGo, which has full-frame double buffers in PSRAM, no direct mode and no GPU. Prefer small invalidation areas and pre-rendered alpha images. Verify FPS on hardware (unverified).

**Verifying in the simulator** (`sim/README.md`):
- Run `pio run -e display-sim`, then `./.pio/build/display-sim/program --screenshot out.bmp 4000`, then `sips -s format png out.bmp --out out.png`. The SDL driver already masks the image to the 480 px circle (`sim/driver/SdlDriver.cpp:58-73`).
- Interaction: keys 1/2 are the brew/steam buttons, 3-6/t/0 drive the simulated BLE scale, `--ap` gives AP mode, `GAGGIMATE_SIM_SD=1` adds an SD card. The mock controller simulates a full brew.
- Limitation: screenshot mode only captures whatever screen is up after the delay. To screenshot every screen deterministically, add a sim-only flag such as `--screen <id>` / `--brew-at <ms>` in `sim/main.cpp`. That is a small, sim-only change.
- Note that the sim compiles out MQTT/HomeAssistant, BLEScalePlugin, HomeKit and OTA.

### 5. Display constraints
- **Panel:** LilyGo T-RGB 2.1" round 480x480 RGB panel (`boards/LilyGo-T-RGB.json`: ESP32-S3, 16 MB QIO flash, 8 MB OPI PSRAM, 240 MHz). AMOLED (direct mode) and Waveshare panels are also supported (`src/display/drivers/`).
- **Input:**
  - Touch only, one `LV_INDEV_TYPE_POINTER` (`drivers/common/LV_Helper.cpp:94`).
  - **No rotary encoder** anywhere in `src/display`.
  - The only physical inputs are the brew/steam buttons or switches on the controller board, reported over the link. They can be momentary (`settings.isMomentaryButtons()`).
  - Gestures available: swipe up, left and right.
- **LVGL** (`src/display/lv_conf.h`):
  - Color and memory: `LV_COLOR_DEPTH 16`, `LV_COLOR_16_SWAP 0`, `LV_MEM_CUSTOM 1` with `ps_malloc` (LVGL heap in PSRAM).
  - Drawing: `LV_DRAW_COMPLEX 1` (anti-aliased arcs, radius, shadows; AA is on by default at 16 bpp), `LV_SHADOW_CACHE_SIZE 0`, `LV_CIRCLE_CACHE_SIZE 4`, `LV_IMG_CACHE_DEF_SIZE 0`, `LV_GRAD_CACHE_DEF_SIZE 0`, `LV_DITHER_GRADIENT 0`, `LV_LAYER_SIMPLE_BUF_SIZE 24K`.
  - Timing: refresh period 10 ms, input read 30 ms. No GPU.
  - Image decoders: PNG 1, BMP 1, SJPG 1, GIF 0. QRCODE 1. TINY_TTF 0, FREETYPE 0, SNAPSHOT 0.
  - Widgets enabled: arc, bar, btnmatrix, canvas, checkbox, dropdown, img, label, line, roller, slider, switch, textarea, table, animimg, calendar, chart, colorwheel, imgbtn, keyboard, list, meter, span, spinbox, spinner, tabview.
  - Widgets disabled: led, menu, msgbox, tileview, win. Layouts: flex on, grid off.
  - Themes: default (light, grow-on-press, 80 ms transitions), basic, mono.
- **Draw buffers:** two full-frame 480x480 RGB565 buffers in PSRAM (one in direct mode on AMOLED), with `full_refresh = 0`.