# Web v3: the display's design on the web

The web UI (`web/`) now uses the display's "v3 minimal" design (`docs/design/v2/spec.md`, prototype
`docs/design/v2/prototype/index.html`): a rust and copper ground with a fine grain, cream type,
Fraunces numerals, Nunito Regular words, hairlines, one solid cream disc for the main action, and
the translucent Bloom as the motion. Every page is one centred column at 360, 390 and 1440 px.
The plan is in `plan.md`.

## What changed

- **Foundation** (`web/src/ui/`):
  - The v3 tokens; the old "Manometer" aliases are removed.
  - Primitives: Disc, GlyphButton, Capsule, Tabs, ListRow, Field, Dialog, Popover, Numeral.
  - `Stage`, a 480-unit layout that matches the display, with a hairline dial track.
  - `Bloom`, a canvas port of the display renderer that clears petals behind text so the text
    keeps AA contrast, and `BloomMark`.
  - The shell: a centred header with a quiet row of status glyphs, and a bottom band on phones.
- **Machine** (`web/src/pages/Home/`): one Stage that behaves like the display.
  - Standby clock, then power on to the Brew, Steam and Water menu, which switches the mode.
    Turn off from the menu, then "Turning off".
  - Heating, then ready within 1.5 °C. Start, including a second coffee, appears only at
    temperature.
  - Steam shows the real temperature and "Steam ready".
  - Adjust, the favourites picker, brewing, done, flush and grind.
  - Under the Stage: Last shot and Smart Dose.
- **Profiles**: a centred list and a single-column editor with a honey curve and a save band
  fixed to the bottom.
- **History, Analyzer and Statistics**: no cards. The Analyzer has bare "Choose a shot" and
  "Choose a profile" words and a one-line empty state. The Statistics toolbar is centred, with
  the full date range on its own line.
- **Settings, the setup wizard and the app screens**: centred tab words and one column. On phones,
  each field stacks label, help and control on the centre line. The save band is fixed to the
  bottom.
- **Not changed**: every route and feature works as before. The `/ws` and REST traffic is
  byte-identical, Lingui catalogs are re-extracted, and no em dashes were added.
- **Size**: about 28 KB less flash than HEAD. The dead Home cards, `panelDefinitions.js`, 11
  unused components, 2 unused utils and Nunito SemiBold are deleted.

## Round 7 (owner feedback, Home only)

- **Always-on clock in standby.** The Stage darkens to a deep round face, the clock is drawn
  smaller (96) at half strength with the short date under it in latte, and it changes once a
  minute (`useClock` only re-renders on the minute; the Bloom is off). No arcs on it. On the panel
  this is a minimum-PWM backlight with one redraw a minute; the T-RGB panel is an IPS LCD, so no
  burn-in, but a shift of a few px every few minutes costs nothing.
- **Power-on is a power button.** Standby's disc is the quiet glass ⏻ (cream 10 % on the dark face,
  14 % glass on hover), never the solid cream Start. "Turning off" keeps its glass ⏻.
- **No circle fills with the heating.** The menu's current mode keeps its cream ring when ready
  and a faint ring while heating, and the disc on the brew, steam, water and Done screens is an
  empty glass disc while the boiler heats or recovers (it was a disc filling from the centre); it
  turns into the solid ▶ only at the target. The heating shows only on the left arc.
- **The left arc on every screen of a machine that is on** (menu, brew heating, ready and cooling,
  adjust, brewing, done, steam, water and pouring, flush, grind, turning off), with the target as a
  hairline tick across the arc and the fill rising from the bottom to the reading. Scales fixed
  per mode (`web/src/pages/Home/boilerArc.js`), the same as the panel: steam and the hot-boiler
  fault 20 to 170 °C (135 at 77 %), brew, water, grind and turning off 20 to 140 °C (93 at 61 %, so
  135 after steam still shows above the tick). The tick is drawn over the fill, as on the panel.
  Honey while more than 1.5 ° from the target (climbing, recovering after a shot, or above it and
  cooling back past the tick), cream at it; cream while brewing. Turning off aims at 50 °.
  No labels, the right (pressure) arc is unchanged.
- Screenshots in `r7/` (`<state>-1440.png`, `<state>-390.png`): standby, shutdown, menu,
  menu-heating, heating, ready, cooling, adjust, brewing, done, steam, steam-ready, water,
  water-run, flush, grind.

## Screenshots

- `overview.png`: contact sheet of the main routes, each at 1440 and 390.
- `final/`: the current state at 1440x900 and 390x844 (`<name>-1440.png` and `<name>-390.png`).
  - Machine: `machine`, `machine-heating`, `machine-cooling`, `machine-brewing`, `machine-done`,
    `machine-menu`, `machine-standby`, `machine-shutdown`, `machine-adjust`, `machine-steam`,
    `machine-steam-ready`, `machine-water`, `machine-fault`, `machine-noscale`, `home-picker`.
  - Profiles: `profiles`, `profile-editor`, `profile-editor-saveband`, `profile-new`.
  - Shots: `history`, `history-open`, `analyzer`, `analyzer-library`, `statistics`.
  - Settings: `settings-general`, `-machine`, `-calibration`, `-bluetooth`, `-plugins`, `-system`.
  - Other: `setup`, `not-found`, `ui-gallery`.
- `baseline/`: the web before v3, for comparison.
- `A/` and the `home-*`, `profiles-*`, `history-*` and `settings-*` files in this folder: the
  intermediate shots from each implementation group, kept for reference.

Everything was photographed against the dev mock (`web/scripts/dev-mock/`), never against the
machine.
