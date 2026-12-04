AnitaMate web UI map for the rewrite (read-only research, no files modified)

Root: /Users/razvanmac/Repositories/Personal/anitamate/web. About 63.7k lines in src, 143 .jsx files using className. Everything below was checked in the files unless it is marked UNVERIFIED.

## 1. Stack and build

**package.json** (/Users/razvanmac/Repositories/Personal/anitamate/web/package.json)
- Core: Preact 10, preact-iso (router, lazy, ErrorBoundary), @preact/signals, preact-fetching (useQuery).
- Styling: Tailwind 4 via @tailwindcss/vite. There is no tailwind.config in web/. The root /Users/razvanmac/Repositories/Personal/anitamate/tailwind.config.js is a legacy v3 stub and unused. daisyUI 5 is loaded as `@plugin 'daisyui'` inside src/style.css.
- Other deps: chart.js 4 with the dayjs adapter and the annotation plugin, FontAwesome 7 (per-icon imports), idb (IndexedDB), sortablejs, @floating-ui/dom, dayjs.
- Capacitor 8: core, preferences, filesystem, share, local-notifications, splash, plus @capgo/capacitor-updater.
- i18n: Lingui 6 with the babel macro and the vite plugin. Messages live in .po files.
- Scripts: dev, build, build:app / dev:app (`--mode app`), i18n:extract (`lingui extract --clean`), lint, format.
- There is no npm test script. /Users/razvanmac/Repositories/Personal/anitamate/web/test/*.test.js are plain `node --test` files covering ApiService reconnect, scale history and water level. They stub modules with `registerHooks`. CI (.github/workflows/check.yml) only runs `platformio check`. It does not run web lint or tests.

**vite.config.js**
- Plugins: preact with the Lingui macro, lingui(), tailwindcss(). In app mode an extra plugin rewrites the viewport to `viewport-fit=cover`, no zoom.
- `BUNDLE_VERSION` comes from `git describe`, app builds only.
- Output: hash-only names (`assets/[hash].js`). The comment says this works around a 32-char path limit on SPIFFS/LittleFS. The UI is now embedded in firmware, so that limit is probably obsolete. UNVERIFIED whether WebUIPlugin has its own path limit, so the safest choice is to keep the naming.
- Output dirs: dist/ for firmware, dist-app/ for Capacitor.
- Dev server proxies `/api` and `/ws` to localhost:8080 (the sim). The target is hardcoded.

**Lingui** (lingui.config.js)
- sourceLocale en. Locales: en, de, it, fr, es, pt, ja, zh. Catalogs at src/locales/{locale}/messages.po, about 1553 msgids, line numbers off.
- src/i18n.js picks the locale from the stored preference ('gaggimate.locale') or the browser language, and lazy-imports each catalog as its own chunk.

**Capacitor app mode**
- Config: capacitor.config.json (appId eu.gaggimate.mobile, webDir dist-app). `.env.app` sets VITE_PLATFORM=app.
- src/app/* holds the multi-machine store (Preferences), discovery, ConnectionGate, MachineSetup, MachineSwitcher, notifications, updates and share.
- The firmware build tree-shakes this code through `isApp` and `/* @__PURE__ */` markers.
- web/android and web/ios are absent and listed in .upstream-ignore.

**Theme**
- src/style.css (780 lines) defines four daisyUI themes: light, dark, coffee, nord. All are blue/purple defaults.
- index.html applies the saved theme before load (key 'gaggimate-daisyui-theme'). src/utils/themeManager.js offers 'system' plus those four.

**How the UI gets into the firmware** (/Users/razvanmac/Repositories/Personal/anitamate/scripts/build_webui.sh)
1. `npm ci && npm run build`.
2. gzip -f dist/assets/*.js, *.css and dist/*.html in place.
3. `embed_webui.py --src web/dist --out src/display/webassets`. It concatenates every file into web_ui.bin, writes web_ui_blob.S (`.incbin` into `.rodata.embedded`, stamped with a sha256 so SCons rebuilds) and web_ui_manifest.h (path, offset, length, content type, gzip flag) for WebUIPlugin.
- The output is git-ignored.
- `embed_webui_pre.py`, a PlatformIO pre-hook, writes an empty stub if no bundle exists. `sim_webui_dep.py` makes the sim re-embed when web_ui.bin changes.
- Content types already cover woff/woff2/svg/png, so self-hosted fonts would be served correctly.

**Size limit.** Nothing in the scripts or workflows enforces one. The real ceiling is the app partition:
- Partition table (from .pio/build/display/partitions.bin, default_16MB.csv): app0 and app1 are each 0x640000 = 6,553,600 B.
- Current local firmware.bin: 3,990,736 B. That includes web_ui.bin at 792,028 B (99 gz assets, dist about 1.0 MB).
- Headroom is therefore about 2.5 MB. These numbers come from the current local build, not CI.
- Initial page load is about 99 KB gz: entry JS 53 KB, CSS 31.7 KB, plus 3 small chunks. The largest lazy chunks are 70, 66, 62 and 53 KB gz.

## 2. Routes, shell and layers to keep

**Routes** (src/index.jsx, all lazy)
- `/` Home dashboard
- `/setup` SetupWizard. It is also forced whenever `setupNeeded`.
- `/dashboard-settings` dashboard layout and panel customiser
- `/profiles` ProfileList (1223 lines): system, extraction and utility groups, favorites, drag reorder, import/export/duplicate, profile covers, Visualizer upload
- `/profiles/:id` ProfileEdit: Standard and Extended (phases and targets) forms, plus image upload
- `/settings/:tab?` with tabs general, machine, calibration, plugins, bluetooth, system
- `/app-settings` (app only)
- `/history` ShotHistory: parses the binary index and .slog files, notes, delete, export, chart
- `/analyzer` and `/analyzer/:source/:id` ShotAnalyzer, about 25k lines
- `/statistics` and `/statistics/:sourceAlias/:profileName`
- Legacy redirects: /ota, /scales, /pidtune
- 404

**Shell**
- The App component in src/index.jsx: a flex screen with safe-area padding, a collapsible Navigation sidebar (src/components/Navigation.jsx, 370 lines, with sections, a random emoji footer and the MachineSwitcher), a FAB on mobile, and an ErrorBoundary.
- Shared components: PageLayout, PageHeader, Card, TabBar, SettingsFormField, ConfirmButton, Tooltip and the skeletons.

**Keep verbatim (non-visual)**
- src/services/ApiService.js
  - WebSocket client: reconnect with backoff, `request()` matches responses by rid with a 30 s timeout, `on`/`off` listeners.
  - `_onStatus` merges partial `evt:status` frames (short keys such as ct, tt, pr, fl, m, p, process, warn, sys, cw, bc, sbat) into the `machine` signal: status, capabilities and history (last 600 entries).
  - Settings cache helpers.
- src/services/hooks.js: useApiService and useProfileList (signals with retry). Also VisualizerService.js.
- WS message types in use:
  - profiles: list, load, save, delete, select, favorite, unfavorite, reorder
  - process: activate, deactivate, clear
  - targets and temperature: change-mode, raise/lower-temp, raise/lower and change brew/grind target
  - grind: activate, deactivate
  - steam: toggle
  - flush: start, stop
  - history: delete, delete-all, notes get/save, rebuild
  - OTA and autotune: ota-settings, ota-start, autotune-start
  - scale: tare
  - smart-dose: set, adjust, calibrate
  - setup: test start/abort
  - wifi: scan
  - cleaning: `req:cleaning:*`
  - mahlkonig: status
  - brew: confirm:cancel
  - events: evt:status, evt:ota-progress, evt:autotune-result, evt:autotune-failed, evt:brew:confirm(:cancel), evt:scale:{scan:complete, connect:error, connect:success, disconnect}, evt:hardware-scale, evt:history-*, evt:shot-finished-stats, evt:setup:test, evt:wifi:scan
  - The spec is /Users/razvanmac/Repositories/Personal/anitamate/docs/websocket-api.yaml (796 lines). Notes are in docs/shot-notes-api.md.
- REST endpoints (firmware WebUIPlugin.cpp):
  - /api/settings (GET/POST form), /api/status, /api/machine-profiles, /api/profiles/image, /api/core-dump
  - /api/history/index.bin, /api/history/recent.bin, /api/history/{id}.slog
  - /api/scales/{list, scan, connect, forget, info}
- Pure-JS logic, no JSX:
  - src/utils/*: machineProfiles, profileCover, profileImage, warnings, waterLevel, grind, smartDoseSettings, pumpFlowCalibration, scaleModels, settingsRequest, metricDefinitions/panelDefinitions (labels via msg), download, uuid
  - src/data/machineProfiles/*.json and machineProfileFields.json
  - src/config/zones.js
  - pages/ProfileList/TclConverter.js and utils.js
  - pages/ShotHistory/parseBinaryIndex.js, parseBinaryShot.js, exportShot.js
  - pages/ShotAnalyzer/services/** (analyzer/*, LibraryService, IndexedDBService, NotesService, ReplayVideoExportService) and pages/ShotAnalyzer/utils/*
  - pages/Statistics/services/StatisticsService.js and utils/* (search DSL, trend buckets)
  - pages/Settings/settingsForm.js, pages/SetupWizard/setupState.js
  - pages/Home/useDashboardState.js (derived dashboard state) and pages/Home/utils.js
  - components/PumpFlowCalibration/usePumpFlowCalibration.js, api.js, profile.js
  - src/app/*.js (non-JSX)
  - i18n.js
- I checked services/analyzer, ShotAnalyzer/utils, Statistics services/utils and src/utils for `className` or preact imports and found none. They are presentation-free.
- Pages import from each other: RecentShotsCard pulls in ShotHistory/parseBinaryIndex and ShotAnalyzer/utils/formatting, Statistics pulls in ShotAnalyzer LibraryService/analyzerUtils, and DashboardSettings reuses the Home cards.

## 3. Features and complexity

| Area | Rough size | What it covers | Complexity |
|---|---|---|---|
| Dashboard | about 1.7k lines | OverviewChart (Chart.js live temp/pressure/flow/weight); sidebar cards: Mode, Profile, Favorites, Action (start/stop/flush), MetricsGrid, WaterLevel, MachineLevels, RecentShots; BrewConfirm modal; dashboard modes and layouts in dashboardManager (562 lines, all in localStorage) | Medium. The redesign core. |
| Profiles | list 1.2k, editor 1.8k, ExtendedPhase 608 | | High in the editor |
| Shot history | about 2.4k | binary parsing, notes, chart | Medium |
| Shot analyzer | about 25k | compare charts, replay video export, library from IndexedDB plus device | Very high |
| Statistics | about 7.5k | | High |
| Settings, general | 505 | | |
| Settings, machine | 892 | PID, pump, hardware scale calibration, machine profile apply | |
| Settings, calibration | 227 + PumpFlowCalibration | autotune | |
| Settings, plugins | PluginCard 538, SmartDose 300 | AutoWakeup schedules, HomeKit (QR image), Boiler Refill, Smart Grind (Tasmota), Mahlkönig, "Home Assistant over MQTT (Deprecated)": haIP/haPort/haUser/haPassword/haTopic, with the UI text pointing users to github.com/gaggimate/ha-integration | |
| Settings, bluetooth | 431 | firmware-side BLE scales via /api/scales/*: scan, list, connect, forget, battery, error banners | |
| Settings, system | 506 | OTA (channel, display/controller/headless updates via WS ota-*), storage, heap, support data, rebuild history, rerun wizard | |
| Setup wizard | about 1.3k | Wifi, Machine, Plugins and Test steps | |

**Firmware plugins** (src/display/plugins/): MQTTPlugin (the Home Assistant discovery is here), HomekitPlugin and BLEScalePlugin. The sim compiles out MQTT/HA, HomeKit, BLE scales, mDNS and OTA, so those screens can only be fully tested on a device.

**About Crema's scales:** Crema connects scales from the phone (src/scales/acaia.ts, ble.native.ts, drivers.ts). In AnitaMate the ESP32 talks to the scale, so the web UI only manages it over REST/WS. Web Bluetooth does not work in iOS Safari. Reusing Crema's drivers would mean either new firmware drivers or Capacitor app-only BLE.

Crema tokens (/Users/razvanmac/Repositories/Crema/crema/src/theme/tokens.json): linen #f1ebe3, porcelain #fbf8f3, ink #2b211c, roast #5b4a40, haze #9a8d82, caramel #a77b55, brand #3a2a22, mist #e7ded3, good #6c7c5f, warn #b0864c, bad #a3584a, cream #f6ede2. Radius sm 14 / md 16 / lg 26 / sheet 30. Motion 150 / 200 / 400 ms.

## 4. Proposed rewrite architecture

**Keep verbatim**
- Everything listed under "Keep verbatim" in section 2.
- Build pipeline (vite.config.js, build_webui.sh, embed scripts), lingui.config.js and the locales, Capacitor config.
- Chart.js, but restyled through the existing chartTheme helpers or new option builders.

**Replace**
- index.jsx shell, Navigation, Card, PageHeader, TabBar, SettingsFormField, skeletons.
- All page JSX and the daisyUI themes in style.css.
- themeManager: one latte theme, plus an optional dark one later.

**daisyUI.** Its classes are used everywhere (input ×222, btn ×163, select ×119, loading ×74, tab ×65 ...). There are two options:
- (a) Drop daisyUI and build a small in-house set of primitives: Button, Field, Toggle, Segmented, Sheet, Dial/ArcGauge, Stat, List.
- (b) Keep daisyUI only so screens that have not been ported yet still render while the work is in progress.

The recommendation is (b) during migration and (a) at the end.

**Folder layout.** Edit pages in place, page by page, and add new shared folders:
- src/ui/tokens.css: CSS custom properties `--am-bg`, `--am-surface`, `--am-ink`, `--am-rust`, `--am-caramel`, `--am-petal`, `--am-arc-temp`, `--am-arc-pressure`, plus radii, motion and font stacks. Map them into Tailwind 4 with `@theme { --color-latte: var(--am-bg); ... }` so utilities like `bg-latte` and `text-rust` work.
- src/ui/primitives/*
- src/ui/instruments/*: SideArc (SVG thin left/right arcs with no labels), BigNumeral, PetalButton

New code lives in new files, so conflicts in upstream syncs stay limited to the page files that were rewritten.

**Upstream sync**
- AnitaMate syncs by applying the upstream diff (scripts/upstream-sync.sh, `git apply --3way`, with `.upstream-ignore` exclusions). It does not merge.
- Upstream web changes concentrate in pages/*. Once a page is rewritten, most upstream patches to it will conflict.
- Mitigations:
  - Keep logic in the untouched services, utils and hooks so upstream logic fixes still apply cleanly.
  - Add rewritten page JSX paths to .upstream-ignore, or accept and resolve the conflicts, and record in UPSTREAM-NOTES which upstream web features to port by hand.
  - Do not rename or move the logic files.
  - Keep the `evt:status` key mapping in ApiService intact.

**Lingui**
- Keep using `<Trans>`, `t` and `msg`, and reuse the existing message texts wherever the wording is the same, so the 8 translations survive.
- Run `npm run i18n:extract` after each page. `--clean` drops strings that are no longer used.
- The minimal-label design reduces the number of strings. Keep aria-labels translated so the unlabelled arcs stay accessible.

**Fonts.** A serif display face for the numerals should be self-hosted as a subset woff2: digits and a few glyphs, roughly 15 to 30 KB. It fits easily in the about 2.5 MB headroom. Keep the initial load near or below today's 99 KB gz.

**Dev and test**
- Sim:
  1. Run `scripts/build_webui.sh` once.
  2. Run `pio run -e display-sim -t run`. It serves the UI and WS on localhost:8080.
  3. Run `cd web && npm run dev`. Vite at :5173 proxies /api and /ws to :8080.
  4. Keys 1/2 trigger brew/steam and 3-6/t/0 drive the simulated scale, so the live dashboard and weight UI can be exercised.
- Live device: the proxy target is hardcoded, so make it configurable, for example `target: process.env.AM_TARGET ?? 'http://localhost:8080'`, then use `AM_TARGET=http://anitamate.local npm run dev`.
- Final check: rebuild with build_webui.sh, flash, and compare the size of web_ui.bin against the 792 KB baseline.
- Add `"test": "node --test test/"` and run it together with lint.
- Use the sim's `--screenshot` for the round display only. The web UI needs a browser, for example agent-browser at mobile and desktop widths.

**Phasing**
1. Tokens, primitives and shell.
2. Dashboard with SideArc instruments and the live chart.
3. Profiles list and editor.
4. Settings tabs, including the scales flow and a non-deprecated Home Assistant section. This needs a product decision: keep MQTT discovery, which still exists in MQTTPlugin.cpp, or document the external ha-integration that uses the WS API.
5. History.
6. Setup wizard.
7. Analyzer and Statistics. Reskin these through tokens instead of rewriting them because of their size and logic density.

**Still UNVERIFIED**
- Whether WebUIPlugin limits asset path length.
- Firmware size in CI release builds, since the numbers above come from the local .pio build.
- Whether the Capacitor app currently builds, since there are no ios or android dirs in the repo.