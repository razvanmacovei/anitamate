# Web v3: the web UI in the display's "v3 minimal" language

Owner request (2026-12-05): "să refaci și web cu noul design de la display", redo the web with the new display design.

Branch `feature/redesign`, nothing committed, nothing flashed. This file is the audit, the design, and the work split for parallel implementers. Where it and the display spec disagree on something the display shows, the display wins: `docs/design/v2/spec.md` section "v3 Minimal (revision 5)" with its round 6 changes in "v3.9" (power flow, status row, menu as mode switch, live Steam, Start gated on temperature after a shot, no Undo), `docs/design/v2/owner-notes.md`, and the built prototype `docs/design/v2/prototype/index.html`. The prototype is being revised in parallel (it is already at "round 6", newer than `scratchpad/v2/src.html`): before coding any screen, read the matching function in the built `index.html` (search for `SCR.<name>=`, `primOf`, `ringBtn`, `statusRow`, `IC={`).

---

## 0. Audit of the current web (baseline)

### 0.1 Health

| Check | Result |
|---|---|
| `npm run build` (web/) | builds in 1.3 s; main CSS 202 KB (daisyUI plus legacy overrides), largest JS chunk 262 KB |
| `node --test test/` | 26 pass, 0 fail |
| `npx eslint src` | 0 errors, 10 warnings |
| Baseline screenshots | `docs/design/impl/web-v3/baseline/<route>-1440.png` and `-390.png` (machine ready, heating, brewing, done, standby, steam, no scale; profiles, editor, new profile; history, analyzer, statistics; six settings tabs; setup; 404) |

### 0.2 What the web is today

- Theme "Manometer" on light latte paper (`--am-paper #F7EFE6`, ink `#292019`, rust `#8C3D21` as "the mark"), Fraunces Soft numerals, Nunito 500 and 600 words. Tokens in `web/src/ui/tokens.css` (CSS variables, Tailwind `@theme inline`) mirrored in `web/src/ui/tokens.js` (canvas).
- Pages use semantic token classes, not hex: `text-ink` 95 uses, `text-roast` 81, `text-rust` 12, `bg-well` 8, `bg-press` 6; `--am-*` variables about 200 uses. Raw hex is concentrated in `src/style.css` (daisyUI theme and the analyzer/statistics variables, 79), the analyzer chart constants (about 40) and `Statistics/components/TrendChart.jsx` (9). This is what makes a single foundation pass able to flip the whole app to rust and cream.
- daisyUI is still loaded for the legacy pages. Heavy users: Shot Analyzer (322 `base-content`-style classes, 27 FontAwesome imports), Statistics (125), `src/app/*` (Capacitor), `src/components/*`. Profiles, History, Settings, Setup, Home use the `src/ui` primitives.
- Shell (`src/ui/shell/AppShell.jsx`): logo plus wordmark left, four section words centred (desktop), text status right ("Precisa, 0.0 g", "Tank 70%"); phone: bottom word bar. Page widths: wide 1312, split 936, text 640, form 520.
- Home (`src/pages/Home/MachinePanel.jsx`, 664 lines): the "Instrument" (two side arcs with tracks, graduations, rust setpoint index, arc-end values), mode words Brew / Steam / Water / Flush / Grind on top, outline action circles (Flush, Start, Adjust), a status line and "Go to standby", and a second column "Last shot" (chart) plus "Earlier" (three shots). Stacked on phones.
- `src/pages/Home/cards/*`, `utils/panelDefinitions.js` and several `src/components/*` (ConfirmButton, OverviewChart, TabBar, VisualizerUploadModal, SmartDose*, WarningIcon, SkeletonBlock users) are dead code: nothing imports `panelDefinitions`.

### 0.3 What the screenshots show against the owner's rejections

| Owner rejected | Where it shows today |
|---|---|
| light latte background | every page |
| dashboard look | Home desktop: instrument left, chart column right, "Earlier" table |
| heavy outlines, outline everything | outline action circles with captions, 2 px rust primary ring, filled input wells, outlined pills |
| text-heavy | Home: "Heating, 60 of 93 °C", "Go to standby", "Use the steam knob", "In 28 s, peak 9.1 bar, average flow 2.1 ml/s."; header status in words |
| not centred | Settings desktop (232 px index left of a 640 column), Profiles desktop (list left, editor right), phone pages left aligned, Analyzer and Statistics toolbars |
| generic AI template | Analyzer and Statistics still daisyUI cards, badges, dropdowns |

### 0.4 How screenshots were taken before, and how to take them now

Previous agents ran the native display simulator on :8080 (`pio run -e display-sim`, not built in `.pio/build` today) behind a read-only proxy (`scratchpad/proxy.mjs`, :5199) and drove headless Chrome over CDP (`scratchpad/cdp-shot.mjs`); `scratchpad/cap.sh` used `agent-browser`. Results are in `docs/design/impl/web` and `docs/design/impl/web-v2`.

For this pass there is a stand-alone mock that needs no simulator and never talks to a machine:

```sh
SP=/private/tmp/claude-501/s/319674302753/scratchpad
node $SP/web-v3/mock-backend.mjs &            # :8080, the port vite.config.js already proxies /api and /ws to
cd /Users/razvanmac/Repositories/Personal/anitamate/web && npx vite --port 5173 --strictPort &
python3 $SP/web-v3/jobs.py <outdir> [route names...] > /tmp/jobs.json   # 1440x900 and 390x844
node $SP/web-v3/shot.mjs /tmp/jobs.json      # CDP_PORT=93xx for a second Chrome in parallel
```

- `mock-backend.mjs`: `/api/settings` (from `scratchpad/settings-mock.json`, `setupDone` true; `SETUP=1` gives the wizard), `/api/history/*` (`scratchpad/fakehist`), `/api/scales/*`, `/api/machine-profiles`; `/ws` answers every `req:*` with `res:*` (profiles from `web/src/mocks/profiles.json`) and pushes `evt:status` at 4 Hz. Writes are acknowledged and ignored (logged as IGNORED).
- Scenarios per browser through cookies `am_scenario` (ready, heating, brewing, done, standby, steam, water, fault, offline-scale) and `am_t0` (shot start, epoch ms). `shot.mjs` sets them per job, so several implementers can share one mock and one vite. For a manual browser: `document.cookie='am_scenario=brewing'; document.cookie='am_t0='+(Date.now()-14000)` then reload.
- Real device (anitamate.local, 192.168.0.49): never send brew, steam, flush, mode change, profile save or select, settings save or OTA to it. Use it, if at all, for read-only GETs. Never point a dev server at it.

---

## 1. The language, translated to a web page

What carries over from the display, unchanged: deep rust ground, cream type, Fraunces Soft numerals with small units sitting on the numerals' baseline, Nunito Regular words, very few words, no boxes around things, hairlines of 1.5 to 2 px, one solid cream circle for the main action, glass (cream 14%) for Stop and not-ready, the Bloom as the signature motion, side arcs without labels, honey as the only "moving toward a target" accent, sage and coral only for shot verdicts.

What the web adds because it is a page and not a disc: scrolling content below the stage, forms and lists (drawn without cards: space, hairline separators, centred columns), keyboard focus, hover on fine pointers.

Five rules every implementer applies:

1. **Centred.** Every page is one centred column at 390 and at 1440. No left index columns, no two-column dashboards. Wide content (analyzer chart, statistics) is centred too, with equal margins.
2. **Few words.** If a glyph, a number or position says it, drop the sentence. Help text stays in settings (it explains what a setting does) but in latte and short.
3. **No boxes.** No card backgrounds, no borders around groups, no shadows. A glass fill (cream 6 to 14%) exists only while something is pressed, hovered, selected, or for an input's field.
4. **One solid cream thing per view.** The main action (Start, Save, Continue). Everything else is a bare word, a bare glyph, or glass.
5. **Hairlines only.** 1.5 px (separators 1 px), 2 px max, round caps.

---

## 2. Tokens (group A, `web/src/ui/tokens.css`, `web/src/ui/tokens.js`)

### 2.1 Palette (exact, from the prototype's `C` object and spec 1.1)

| Token | Hex | Role on the web |
|---|---|---|
| `copper` | `#8C4A2C` | centre of the page ground gradient |
| `ground` | `#84432A` | page ground (flat fallback), bottom nav band |
| `rim` | `#6A3018` | edge of the ground gradient |
| `deep` | `#5A2813` | dialogs, sheets, popovers, tooltips (opaque); glyphs and text on solid cream |
| `cream` | `#F6E8D8` | primary text, numerals, glyphs, arcs, solid controls |
| `latte` | `#F0DCC8` | secondary text, units, captions, help, inactive nav words |
| `honey` | `#F8D38A` | the one accent: heading toward a target (heating arc, ↑ ↓ arrow, progress), warnings, focus ring, the selected setpoint, the weight trace |
| `sage` | `#CDE3B2` | "Ready" dot, shot time inside the window, good verdict, chart window bar |
| `coral` | `#FFC3B0` | slow verdict, time after the window, errors. Text only at 24 px or larger, or on `ground`/`rim`/`deep` (see 2.3) |

Translucent cream recipes (use these, not ad hoc opacities):

| Name | Value | Opaque on ground (for canvas) | Use |
|---|---|---|---|
| `glass` | cream 14% | `#945A42` | Stop disc, not-ready disc, pressed state, selected row |
| `glass-soft` | cream 8% | `#8D5038` | input field fill, hover on fine pointers |
| `hair` | cream 22% | `#9D6750` | separators between rows and sections (1 px) |
| `line` | cream 35% | `#AC7D67` | pair divider, inline link underline, chart baseline |
| `faint` | cream 60% | `#C8A692` | input baseline, status glyphs at rest, disabled glyphs (non-text, 3:1) |
| `travel` | cream 55% | `#C39E8A` | the hero numeral while the boiler travels (large text only) |

### 2.2 Ground

`html` background: `#84432A`. A fixed layer behind everything (`body::before { position: fixed; inset: 0; z-index: -1 }`, never `background-attachment: fixed`, which repaints on mobile scroll):

```css
background: radial-gradient(120% 90% at 50% 32%, #8C4A2C 0%, #84432A 58%, #6A3018 100%);
```

Optional grain like the display (7%) only if it stays under 2 KB as an SVG `feTurbulence` data URI; skip it if it costs paint time. `color-scheme: dark`, `<meta name="theme-color" content="#84432A">`, manifest `theme_color` and `background_color` `#84432A`.

### 2.3 Contrast (measured; WCAG 2.x)

| Text | on copper (worst, page centre) | on ground | on rim | on deep |
|---|---|---|---|---|
| cream | 5.57 | 6.19 | 8.52 | 9.99 |
| latte | 5.04 | 5.60 | 7.70 | 9.03 |
| honey | 4.69 | 5.21 | 7.16 | 8.40 |
| sage | 4.86 | 5.40 | 7.43 | 8.71 |
| coral | 4.37 (large only) | 4.86 | 6.68 | 7.83 |
| cream on glass (14%) | | 4.59 | | |
| deep on solid cream | 9.99 | | | |

Consequences: body text (cream, latte) passes AA everywhere. Never put small text at reduced opacity: cream at 80% is 4.61 on ground but 4.20 on copper, so words are cream or latte at 100%; opacities below 100% are for numerals of 24 px and up (3:1 rule: `travel` 55% is 3.04 on ground) and for non-text graphics (`faint` 60% is 3.31, passes 1.4.11). Text over the Bloom only inside its scrims (section 4). Inactive tab words are latte 100%, not dimmed cream.

### 2.4 CSS variables, Tailwind names, and the migration aliases

New variables: `--am-copper --am-ground --am-rim --am-deep --am-cream --am-latte --am-honey --am-sage --am-coral --am-glass --am-glass-soft --am-hair --am-line --am-faint --am-travel`. Tailwind: `bg-ground`, `text-cream`, `text-latte`, `text-honey`, `text-sage`, `text-coral`, `bg-deep`, `bg-glass`, `bg-glass-soft`, `border-hair`, and so on through `@theme inline` (translucent ones as `rgb(246 232 216 / 0.14)` so Tailwind opacity modifiers still work).

So that every page flips to rust in group A's first commit and groups B to E start from a coherent picture, the old names stay as **aliases** until the integration step, remapped to v3 meanings:

| Old token | Now means | v3 value |
|---|---|---|
| paper | ground | `#84432A` |
| porcelain | deep (popover, sheet, open row) | `#5A2813` |
| well | glass-soft | cream 8% |
| press | glass | cream 14% |
| ink | cream | `#F6E8D8` |
| roast | latte | `#F0DCC8` |
| haze | latte (units) | `#F0DCC8` |
| grad | hair | cream 22% |
| scale | line | cream 35% |
| caramel, caramel-text | honey | `#F8D38A` |
| scale-text | latte | `#F0DCC8` |
| rust (the mark) | honey | `#F8D38A` |
| cream (logo bean) | cream | `#F6E8D8` |
| sage | sage | `#CDE3B2` |
| link-underline, -rust | line | cream 35% |

Groups B to E use only the new names in the files they touch. Group A deletes the aliases in the integration step (section 9), after a grep shows no old class or variable left.

### 2.5 `tokens.js`

```js
export const COLORS = Object.freeze({
  copper: '#8C4A2C', ground: '#84432A', rim: '#6A3018', deep: '#5A2813',
  cream: '#F6E8D8', latte: '#F0DCC8', honey: '#F8D38A', sage: '#CDE3B2', coral: '#FFC3B0',
  glass: 'rgba(246,232,216,0.14)', glassSoft: 'rgba(246,232,216,0.08)', hair: 'rgba(246,232,216,0.22)',
  line: 'rgba(246,232,216,0.35)', faint: 'rgba(246,232,216,0.6)',
});
// One meaning per colour on every chart (prototype `chart()`):
export const SERIES = Object.freeze({
  pressure: COLORS.cream,                       // 2 px solid
  weight: COLORS.honey,                         // 2 px solid
  flow: 'rgba(246,232,216,0.45)',               // 1.4 px solid
  temperature: COLORS.latte,                    // 1.2 px, dash [3, 5], 70%
  ghost: 'rgba(246,232,216,0.25)',              // previous shot, dash [4, 6]
  target: 'rgba(248,211,138,0.5)',              // target weight line, dash [2, 6]
  window: COLORS.sage,                          // time window bar on the baseline, 2.5 px
});
export const STROKES = Object.freeze({ hairline: 1, line: 1.5, arc: 2, glyph: 1.6, glyphOnSolid: 2, trace: 2 });
export const BLOOM = /* re-exported from ui/bloom/bloom.js */;
```

Keep `FONTS`, `MOTION`, `prefersReducedMotion` (values in 2.7, 2.8). Old keys (`paper`, `ink`, `roast`...) stay as aliases with the 2.4 mapping until integration, because the analyzer canvas code reads them.

### 2.6 Typography

Fonts: Fraunces Soft Regular (have it) and **Nunito Regular 400** (new). Source for the subset: `~/Library/pnpm/store/v11/links/@expo-google-fonts/nunito/0.4.2/*/node_modules/@expo-google-fonts/nunito/400Regular/Nunito_400Regular.ttf` (OFL), same `pyftsubset` unicode range as `src/assets/fonts/README.md` (the scratchpad `Nunito-Regular.woff2` is ASCII only, 102 glyphs, do not use it). Declare Regular for weights 100 to 550; keep `Nunito-SemiBold.woff2` for 551 to 900 only while the analyzer and statistics still ask for bold (group D removes those requests; then the integration step deletes SemiBold). Delete `Nunito-Medium.woff2`. Preload Fraunces and Nunito Regular in `index.html`. Every v3 word is weight 400; nothing bold.

Measured baselines (from hhea metrics, `line-height: 1`): Fraunces Soft 0.8615 em from the top of the box, Nunito 0.8290 em. The Stage (section 5) uses them to put text on a baseline; group A verifies them in Chrome and Safari.

| Token (Tailwind `text-*`) | Desktop | Phone (under 600 px) | Font | Use |
|---|---|---|---|---|
| `hero` | 120 / 1 | 96 (84 under 360 px) | Fraunces | the one big number: temperature, target, clock, countdown |
| `pair` | 64 / 1 | 52 | Fraunces | "27 s │ 31.0 g" while brewing and done |
| `figure` | 36 / 1 | 30 | Fraunces | list figures (history, profile list), statistics numbers |
| `figure-sm` | 26 / 1 | 22 | Fraunces | secondary figures in rows |
| `title` | 40 / 1.1 | 32 | Fraunces | content titles only: a profile's name in the editor, the setup question |
| `wordmark` | 24 / 1 | 22 | Fraunces | "AnitaMate" in the header |
| `section` | 24 / 1.2 | 22 | Fraunces | settings section names, "Last shot" |
| `name` | 22 / 1.3 | 20 | Nunito | profile name on Home, the screen word ("Steam", "Flush") |
| `line` | 20 / 1.35 | 18 | Nunito | the line under the hero ("↑ 93°", "36 g", "Ready") |
| `body` | 17 / 1.55 | 17 | Nunito | field labels, list primary text, sentences |
| `small` | 16 / 1.45 | 16 | Nunito | help text, nav words, captions, dates, the top line |
| `axis` | 13 / 1 | 13 | Nunito | chart axes and phase names only |

Units: Nunito Regular, latte, 0.28 x the numeral's size (minimum 13 px), 0.08 em gap, sitting on the numerals' baseline. A unit with a descender (`g`) is lifted by 0.24 x its own size so it never drops below the baseline (owner 2026-12-05). The pair uses 20 px units (16 on phones). Temperatures on the hero get the hairline degree ring (r 0.046 x size, 1.5 px, centre 0.655 x size above the baseline, 0.035 x size right of the digits) instead of "°C"; everywhere else "°" in Nunito. Digits in fixed cells (digit 0.56 em, "." and ":" 0.27 em) as today. Sentence case, no all caps, no letter spacing on words, no em dashes.

Drop from the scale: `text-h1/-lg/-sm`, `h2`, `h3`, `label` (600), `link` (600), `caption` (600), `arc`, `arc-sm`, `hero-sm`, `pair-sm`. Keep them as aliases mapped to the nearest v3 token until integration.

### 2.7 Strokes, radii, spacing, layout

- Strokes: arcs 2, glyphs 1.6 (status glyphs 1.5, glyphs on a solid disc 2), separators 1 (`hair`), pair divider 1.5 (`line`), input baseline 1.5 (`faint`, honey 2 when focused), charts per `SERIES`. Nothing thicker.
- Radii: inputs 12 (they have a glass-soft fill), capsules = height / 2, discs 50%. Nothing else is rounded because nothing else has a fill.
- Spacing: Tailwind 4 px scale. Vertical rhythm on content pages: 48 between sections (64 desktop), 16 to 20 row padding, 24 phone gutters, 48 desktop gutters.
- Page columns (centred, `margin-inline: auto`): `stage` 520 (Home), `text` 640 (history, settings, profile editor, profile list), `form` 520 (setup wizard, dialogs), `wide` 1120 (analyzer, statistics). Breakpoints: `sm` 600 (bottom nav below it), `desk` 900 (keep the name; layout switches).
- Hit areas at least 44 px; discs 88.

### 2.8 Motion

- Keep the easing tokens (`ease-out` 0.23,1,0.32,1; `ease-in-out` 0.77,0,0.175,1) and the durations. Add: `--am-dur-word-out` 120 ms, `--am-dur-word-in` 200 ms (screen changes on Home: old words fade out, then new words fade in, never both; disc, arcs and bloom never fade), `--am-dur-ready` 600 ms (hero brightens on arrival), `--am-dur-slide` 260 ms (profile name slides 22 px on ‹ ›).
- Press: glass fill appears while pressed, scale 0.97 on discs. Hover only in `@media (hover: hover) and (pointer: fine)`.
- `prefers-reduced-motion: reduce`: no bloom turn, breath or swell (growth with data stays, drawn without easing), no slide (fade 150 ms), no ready swell, durations shrink as today, press scale 1.

### 2.9 Focus

`:focus-visible { outline: 2px solid var(--am-honey); outline-offset: 3px; border-radius: inherit }`. Honey on ground 5.21:1, on copper 4.69:1, so it passes 1.4.11 everywhere. Discs: the ring follows the disc (offset 4). Inputs: the baseline turns honey 2 px and the outline sits around the field. Never remove an outline without replacing it.

---

## 3. Shared primitives to change (group A)

All in `web/src/ui/`. Keep export names so pages keep compiling; change the look and add the props listed. Update `Gallery.jsx` (`/_ui`, dev only) to show every primitive on rust, and rewrite `README.md` for v3.

| File | Change |
|---|---|
| `tokens.css` | sections 2.1 to 2.9; base styles on ground; selection = glass; scrollbar colours (`scrollbar-color: rgba(246,232,216,.3) transparent`) |
| `tokens.js` | section 2.5 |
| `ui.css` | restyle every `am-*` class to v3 (below); shell classes (section 6) |
| `Glyph.jsx` | port the prototype's 24-grid hairline set (`IC` in the built `index.html`): wifi, bt, slash, cupTop, jug, water, flush, moon, grind, info, power, chevL, chevR, minus, plus, check, alert, play (filled), stop (filled), stopLine (outlined square), restart, up, down, close, update (play is the round 6 re-centred triangle `M7.8 5.8 v12.4 L18 12 z`, filled and stroked 2.2 with round joins, no extra x offset); keep names used today (`next` = chevR, `back` = chevL, `scale`, `steam` = jug, `adjust`, `save`, `saveNew`, `chevronDown`, `bang` = alert, `cup` = cupTop). Draw on a 24 grid (`viewBox='0 0 24 24'`), stroke in px independent of size (`vector-effect: non-scaling-stroke` or stroke = w / scale as the prototype does). Default stroke 1.6. |
| `Numeral.jsx` | units latte, Nunito 400, 0.28 x size (prop `unitScale`), descender lift; new prop `deg` (hairline degree ring, SVG inline element sized in em); new prop `dim` (`travel` 55%, for the travelling hero); `Pair` divider 1.5 px `line`, 0.65 em tall, ending on the baseline; Pair units 20 px desktop / 16 phone |
| `Controls.jsx` | `ActionCircle` becomes the **Disc**: `kind` = `solid` (cream fill, deep glyph 2 px; replaces `primary`), `glass` (cream 14%, cream glyph 1.8; replaces `secondary` and `quiet` where a disc is still wanted), `stop` (glass with the outlined square), `progress` (glass with a solid cream core of radius 36 x h, new prop `progress` 0..1; core honey 75% when `queued`); `size` default 72 desktop, 64 phone, hit 88; `label` is no longer drawn under the disc (aria-label only; a `hint` prop shows a latte `small` word under it on hover and focus for desktop). New `GlyphButton` (bare 26 px latte glyph, glass disc 1.15 x size while pressed or hovered, hit 44) for − + ‹ › flush adjust power. `Pill` becomes the **Capsule**: `kind='solid'` (cream fill, deep text, Nunito 17) for the one main action, `kind='glass'` for a secondary action that needs a shape. `TextLink`: standalone action words are latte `small` with a glass capsule on press and cream on hover, no underline; links inside running text (`inline` prop) keep a 1 px underline in `line` at 3 px offset; `tone='danger'` = coral (only at 17 px on ground: 4.86) |
| `Tabs.jsx` | words latte, active word cream with a 4 px cream dot 10 px below its centre (the prototype's Adjust row); the dot slides 220 ms (jumps under reduced motion). Variants unchanged (`tabs`, `choice`, `nav`); `centered` prop (default true) |
| `ListRow.jsx` | no hover fill hugging text; rows separated by a 1 px `hair` line (`divider` prop, default true, none after the last), 18 px vertical padding; hover (fine pointer) = glass-soft over the full row width with radius 12; `selected` = a 6 px cream dot 14 px left of the content plus cream text (no rust bar). `Sparkline`: 1.5 px latte line, `tone='honey'` for profiles |
| `Ruler.jsx` | value 2 px cream, remaining 1.5 px `hair`, target end tick 2 px honey, no ticks by default |
| `Field.jsx` | `Field`: label `body` cream, help `small` latte, error `small` coral; `layout='row'` (label left, control right) inside the centred column on desktop, `stack` under 600 px. `Input`/`Select`: glass-soft fill, radius 12, no border, a 1.5 px `faint` baseline inset 12 px (honey 2 px on focus), cream text 17 px (16 px minimum for iOS zoom), latte unit. `Toggle`: track 46 x 28, off = `hair` fill with a cream 60% thumb, on = cream fill with a deep thumb. `Stepper`: − and + as `GlyphButton`s around a Fraunces figure. `TextArea`: glass-soft, radius 12 |
| `Dialog.jsx` | `Dialog`: full-viewport deep at 96% (`#5A2813` with a 4% ground show-through), content in the centred 520 column, title Fraunces 32 cream centred, actions centred (one solid Capsule plus words). `Sheet` (phones): deep band from the bottom, radius 24 on the top corners, 28 x 2 handle in cream 45%. Same open/close motion as today |
| `Popover.jsx` | deep, radius 16, no border or shadow, items `body` cream with glass-soft hover |
| `States.jsx` | `EmptyState`: a static `BloomMark` (64 px) above a `section` title and one latte line, centred. `ErrorState`: honey alert glyph instead of the mark. `Loading`: three cream 45% dots breathing (opacity), static under reduced motion, still appears only after 300 ms. `InlineNotice`: glyph plus text, no box: info latte, warning honey, error coral (17 px) |
| `PageTitle.jsx` | centred. Section pages render the h1 visually hidden (the nav already says where you are); `visible` prop for content titles (`title` token) |
| `SideArc.jsx` | v3 arcs: value only (no track, no graduations, no setpoint index), 2 px round caps, r supplied by the caller (the Stage passes 228 x k). Left 130° to 230° = 20 to 160 °C, cream; honey while `moving` (new prop: the boiler is more than 1.5° from its target or above 150 °C); honey melts to cream over 900 ms on arrival. Right 50° to -50° = 0 to 12 bar, opacity (bar - 0.3) / 0.5, hidden at 0. `state='error'` = honey dashes (3 on, 9 off) along the full left arc. Never animates the value itself (it follows data) |
| `Instrument.jsx` | becomes a thin wrapper over `Stage` (section 5) for the setup wizard's test step: two v3 arcs around children, no arc-end values (`leftValue`, `rightValue` ignored, kept in the signature) |
| `RecorderChart.jsx`, `chartTheme.js` | `SERIES` colours and dashes (2.5); axes latte 13 px Nunito 400, no grid, 1 px `line` baseline, 1 s ticks in `hair`, phase names latte 13 on the baseline, sage window bar when the profile has one, tooltips deep with cream text (radius 12, no border). Legend as today (a sentence whose coloured words toggle series) but in the new colours |
| `useMediaQuery.js` | add `useIsPhone()` (`max-width: 599px`) |
| `index.js` | export the new pieces: `Bloom`, `BloomMark`, `Stage`, `StageText`, `GlyphButton`, `Capsule` (alias of Pill), `Disc` (alias of ActionCircle), `useIsPhone` |
| new `bloom/bloom.js`, `bloom/Bloom.jsx`, `bloom/BloomMark.jsx` | section 4 |
| new `Stage.jsx` | section 5 |

Also group A: `web/src/style.css` (daisyUI theme and legacy overrides, analyzer and statistics variables, section 7.4), `web/src/components/GmLogoIcon.jsx` (unchanged drawing, still used by the app screens and the analyzer source marker), `web/src/pages/_404.jsx`, `web/index.html`, `web/public/app.webmanifest`, `web/src/assets/fonts/*`.

---

## 4. The Bloom on the web (group A builds it, group B uses it)

### 4.1 `web/src/ui/bloom/bloom.js` (pure)

A line-for-line ES module port of `scratchpad/v2/anim-bloom.js` (`BLOOM`, `reachOf`, `layout`, `shape`, `bloomGeometry`, `paintBloom`, `scrims`), with two changes:

1. `paintBloom(canvas, b)` takes `b.hollow` and `b.scrims` (arrays of `[cx, cy, rx, ry, alpha]` in the 480 design space) instead of the hard-coded `HOLLOW` / `SCRIM`; the defaults stay the prototype's (`HOLLOW [[240,250,139,96,.6]]`, `SCRIM [[240,304,200,84,.55],[240,64,124,30,.6]]`).
2. It draws into a canvas of any pixel size (`k = width / 480`, as today) and leaves DPR to the caller.

Constants stay exact: 7 petals, `R_BUD` 64, `R_OPEN` 212, `GROW` 0.7, `K_BUD` 0.24, `K_OPEN` 0.74, `FILL_A` 0.10 brewing, `FILL_REST` 0.06 quiet, `TURN` 1.2°/s, `TURN_STOP_TAU` 0.4, `BREATH_T` 4 s, `BREATH_A` 0.06, spiral 0.50 / 0.12 / 0.40, heart R 84 at p 0.5 turning -0.6x, `P_REST` 0.36.

### 4.2 `<Bloom>` (`web/src/ui/bloom/Bloom.jsx`)

```jsx
<Bloom
  state='rest' | 'heat' | 'cool' | 'shot' | 'done' | 'off'
  p={number}          // openness target: shot = grams / target (or seconds / target time without a scale); heat = P_REST * h^(1/0.7); rest = 0.36
  swellKey={readyAt}  // a change plays the one "ready" swell (+6% size, +40% strength, sin² over 1.4 s)
  holes={[heroRef, pairRef, wordRef]} // elements the petals must not cover: scrims are fitted to their boxes (+16% x, +24% y), converted to 480 space
  className='am-stage__bloom'
/>
```

Behaviour, from spec v3.3 and v3.5:

| state | fill | mix (hollow → shot scrims) | turn | breath | p easing |
|---|---|---|---|---|---|
| rest | 0.06 | 0 | none (still) | none | tau 0.7 s |
| heat | 0.06 | 0 | 1.2°/s | 6% over 4 s | tau 0.7 s |
| cool | 0.06 | 0 | none | yes | to 0.36 to 0.42 |
| shot | 0.10 | 1 (blend tau 0.35 s) | 1.2°/s | during preinfusion until 5% of target | on entering shot: 450 ms ease-in-out from current p to the shot's p, then critically damped toward the reading, tau 0.18 s |
| done | 0.10 | 1 | eases out, tau 0.4 s | none | holds; on leaving done: 1.2 s ease-in-out back to 0.36 |
| off | strength to 0 (tau 0.5 s) | | | | |

Implementation rules:

- One `<canvas>` absolutely positioned behind the Stage's words, `aria-hidden`, `pointer-events: none`, CSS size = the Stage size, backing store `size x min(devicePixelRatio, 2)`.
- `requestAnimationFrame` runs only while something moves (turn, breath, an easing not yet settled, a swell). In `rest` nothing moves, so after settling the loop stops: zero cost while the page sits open. Pause on `document.hidden` and when the canvas is off screen (`IntersectionObserver`).
- Frame rate: the browser's, but the turn is time based (degrees per second), so 60 Hz and 120 Hz look the same; no device cadence emulation.
- `prefers-reduced-motion`: turn, breath and swell are off; p jumps to its target when data changes (growth still shows the shot's progress); the canvas redraws only on data changes.
- Accessibility: the canvas is decorative. The Stage carries the meaning (the numbers, and `role='progressbar'` with `aria-valuenow` during a shot).
- Budget: 21 filled circles plus 3 radial-gradient scrims per frame; measure on a phone-sized viewport with 4x CPU throttling in Chrome, target under 4 ms per frame.

### 4.3 `<BloomMark>` (static, SVG)

The resting flower (p 0.36, no turn) as 7 + 7 circles in an SVG, cream 10% each, sized by prop (16 to 96 px). Used as the header mark next to "AnitaMate", above empty states, on the 404 page and the setup wizard's first step. No canvas, no motion.

### 4.4 Where the Bloom appears

Home only (the Stage): resting behind the hero when ready, a breathing bud while heating, opening with the grams while brewing, settling after Done, closed in standby. Nowhere else animated.

---

## 5. The Stage (group A builds it, groups B and E use it)

`web/src/ui/Stage.jsx`: a square that reproduces the display's layout grammar, so Home reads like the panel and the Bloom's scrims line up.

- Size S: 520 px on desktop when the viewport is at least 760 px tall, else 480; phones `min(100vw - 16px, 480px)` (374 at 390). `--k = S / 480` on the element.
- Children are positioned in the 480 design space by baseline: `<StageText y={272} font='display' size={120} min={84}>`; top = `y * k - baseline(font) * fontSize` with the measured baselines (Fraunces 0.8615, Nunito 0.8290), horizontally centred. Font size = `max(size * k, min)`.
- Lines (from the prototype): status row 42, top line 80, name 152, hero 272, line 316, pair 328, disc centre 394, handle 454, side glyphs x 54 and 426 at y 228.
- Layers, back to front: `Bloom` canvas, side arcs (SVG, r 228 x k, 2 px), words (HTML, real text, translatable), the disc (its own layer: never fades with the words).
- `<StageDisc>` places a `Disc` at (240, 394), drawn `72 * k` (minimum 64), hit 88.
- `<StageSides left={...} right={...}>` places two `GlyphButton`s at x 54 and 426, y 228.
- Word changes inside the Stage use the sequential fade (out 120 ms, in 200 ms). Disc glyph cross-fade 150 ms; glass to solid 240 ms; core radius eases (tau 0.3 s).
- Under 360 px wide, the side glyphs move inside to x 70 and 410 so they keep 44 px hit areas on screen.

---

## 6. Shell (group A: `ui/shell/AppShell.jsx`, `HeaderStatus.jsx`, `useHeaderStatus.js`, `Credits.jsx`, `ui.css`)

- **Header** (desktop, 72 px): left `BloomMark` 22 px plus "AnitaMate" (`wordmark`, links to `/`); centre the four section words (Machine, Profiles, Shots, Settings) as `Tabs variant='nav'`, latte, current one cream with the dot; right the **status row**. Under 600 px: the mark and wordmark on the left, the status row on the right, the four words in the bottom band.
- **Status row** (owner request, round 6 `statusRow`, spec v3.9: 17 px glyphs 35 px apart on the panel): bare 18 px glyphs, 1.5 px, 18 px gaps, no words, each with an aria-label and a `title`:
  - Wi-Fi / link: `faint` when the socket is connected; honey, pulsing 1.6 s (static under reduced motion), while reconnecting (replaces the "Reconnecting" word); latte with a slash when disconnected for more than 10 s.
  - Scale (bt glyph): `faint` when connected (title: "Precisa, 0.0 g"); honey pulse while scanning; latte with a slash when not connected. A link to `/settings/bluetooth`.
  - Tank (water glyph): only with a level sensor or tank switch; `faint` normally (title "Tank 70%"), honey when low.
  - Update (arrow-down glyph): only when an update is available, honey, links to `/settings/system`. The dot on the Settings word stays.
  - No live weight in the header any more (Home shows it on the line when something is on the scale).
- **Bottom band** (under 600 px): 64 px plus safe area, opaque `ground`, 1 px `hair` line on top, four words centred in equal columns, current word cream with the dot.
- **Main**: centred page column per section 2.7 (`pageWidthOf` returns `stage`, `text`, `form`, `wide`); 40 px top desktop, 24 phone. Route fade stays (opacity 140 ms).
- **Shots sub-navigation** (History, Analyzer, Statistics): the `ShotsNav` row centred under the header as `Tabs variant='nav'`, without the visible "Shots" title.
- **Setup**: bare frame (mark and wordmark centred, no nav, no status).
- **App builds** (`isApp`): the machine switcher row stays, centred, latte words.
- Skip link, `<main id='main' tabIndex={-1}>` unchanged.

---

## 7. Pages in the v3 language

### 7.1 Home, the machine (group B)

One centred Stage at the top of the page; below it, scrolling, two quiet sections. No second column at any width.

**Views of the Stage** (all from the built prototype, round 6; the web mirrors the panel):

| Machine state (from `useDashboardState`) | Stage |
|---|---|
| Not connected | hero "-" in `travel`, line "Connecting" latte, Wi-Fi glyph honey pulsing; no disc |
| Standby (mode 0) | the clock (browser time, `hero`), line: boiler "41°" latte; glass ⏻ disc ("Turn on", `changeMode(1)`); bloom off. While the boiler is still hot after turning off (above 50 °C): word "Turning off" at 152, hero = boiler in `travel` with the degree ring, line "↓ 50°" (honey arrow) |
| Menu (after turning on, and from the handle on any mode screen) | top line: "62° ↑ 93°" while heating (latte, honey arrow, cream target) or sage dot plus "Ready"; three 124 x k hairline circles in a triangle (Brew at (240,172), Steam (168,298), Water (312,298)): cupTop / jug / water glyph 34, word under it Nunito 16. The machine's current mode: cream 8% fill, ring cream 90% when ready, else a cream 22% ring with a honey progress arc from 12 o'clock (the heating fraction); the others: ring cream 40%. A tap switches the machine mode (`ds.changeMode`) and opens that screen. Then the clock (latte, 398), then a glyph row at 436: flush, grind (only when available), power (off: `changeMode(0)`) |
| Brew, heating | name at 152 (tap: the profile picker, as `ProfilePicker` today); hero = live boiler temperature rounded, `travel`, degree ring; line "↑ 93°"; disc `progress` with the heating fraction, a tap starts nothing and shows the hint "Ready at 93°" on the top line for 2.2 s (round 6: Start exists only at brew temperature, this is also the owner's "a second coffee only once back at temperature"); bloom `heat`; left arc honey |
| Brew, ready (within 1.5 °C of target) | hero snaps to the target and brightens to cream over 600 ms (the ready moment, bloom swell once); line: "36 g" (target; seconds without a scale), latte; tap it to adjust (opens Adjust); when the scale reads above 0.3 g the line shows the live weight in cream instead, tap tares (`req:scale:tare`); ‹ › at 35% opacity at the sides cycle favourite profiles (`req:profiles:select`, name slides 22 px); top line: the last shot "• 27 s 36.2 g" in latte at 80% with the verdict dot, or the first warning in honey with the alert glyph; solid ▶ disc (`ds.activate`); left arc cream |
| Brew, cooling (above target + 1.5) | as heating with "↓ 93°"; disc glass with the flush glyph (`ds.startFlush`, cools faster) |
| Brewing | top: phase word latte at 72 ("Preinfusion", "Extraction"; "Cold 78°" honey when it started more than 3° low; "Scale lost" honey); pair "27 s │ 31.0 g" at 328 (seconds sage inside the profile's window if known, coral after; grams "~31" when estimated without a scale); stop disc (glass, outlined square, `ds.deactivate`); bloom `shot`, p = grams / target; right arc shows pressure; the Stage is a `role='progressbar'`. A tap on the bloom swaps it for the live chart inside the Stage (like the panel's second page), a second tap swaps back |
| Done | top: verdict dot plus one word (Good / Fast / Slow / Short, only when a window or target is known; else "Done"); pair frozen; line under the pair: "9.1 bar  2.1 ml/s" latte `small` (replaces the sentence); after 1.5 s the disc becomes solid ▶ if the boiler is ready, else `progress` (no second coffee until back at temperature); a tap elsewhere on the Stage or 30 s: back to ready (`ds.clear`), bloom closes to 0.36 over 1.2 s |
| Adjust (from the "36 g" line) | the word row Temp / Dose / Yield / Time at 152 (only those the firmware can change today: temperature `raiseTemp/lowerTemp`, yield or time `raiseTarget/lowerTarget`; Dose only if Smart Dose is on), active word cream with the dot; hero = the value with unit; − + at the sides; solid ✓ disc saves and closes Adjust, "Saved" on the top line for 2.5 s. No Undo (owner) |
| Steam (mode 2) | word "Steam" at 152; hero = **actual** steam temperature (`currentSteamTemperature` on dual boilers, else `currentTemperature`) in `travel` with "↑ 135°" while heating; at target: cream, line sage dot plus "Ready"; − + at the sides change the target; disc: `progress` while heating, solid ✓ at temperature ("Back to brew": `changeMode(1)`); the steam knob note becomes the line "Open the steam knob" only when ready and not flowing |
| Water (mode 3) | word "Water"; idle: hero = target with ring, − +, solid ▶ ("Pour"); running: hero "0:12" elapsed, line "90°", stop disc; done: ✓ |
| Grind (mode 4) | word "Grind"; Weight / Time words at 316 (only with a scale); hero = target or the live value; − + when idle; ▶ / stop disc |
| Flush (from the menu or the cooling disc) | word "Flush"; hero = countdown seconds with "s"; stop disc; back to where it came from |
| Fault | honey alert glyph at 120; hero = boiler temperature for temperature faults ("Too hot" honey, "Cool enough" latte below 100 °C) or one line ("Check the temperature sensor", "Turn the machine off and on again"); left arc dashes for a sensor fault; a quiet "System settings" word under it |
| Handle | a 28 x 2 hairline at 454 (cream 45%, glass capsule when pressed), aria "Menu": opens the menu from any mode screen. Escape and the browser back button also return to the menu (B pushes `?menu` with `history.pushState` or keeps it internal; its choice) |

Below the Stage (scrolling), both centred in the 640 column, separated by 64 px:

1. **Last shot**: `section` title "Last shot" left of a latte date, the `RecorderChart` (compact on phones) and its legend sentence. During a shot it is the live chart.
2. **Smart Dose** (only when enabled): today's `SmartDosePanel` content restyled as rows.

The "Earlier" list moves to History (one link "All shots" in latte under the chart). `StatusLines` content is folded into the top line and the disc hint. "Go to standby" is the menu's power glyph. Brew confirm (`BrewConfirmHost` / `BrewConfirmModal`) keeps its logic, drawn as a v3 `Dialog`.

### 7.2 Profiles (group C)

One centred 640 column at every width; the desktop split view (`pf-split`) goes. `/profiles` is the list, `/profiles/:id` and `/profiles/new` the editor as its own page (as phones do today). The "leave without saving" guard stays on the editor page.

- **List**: visually hidden h1; a centred row of words at the top: "New profile", "Import", "Export all" (latte words; "Delete all" moves to the end of the list, coral, behind its confirm dialog). Groups "Favourites" and "All profiles" as latte `small` labels. Each row: profile art 48 px (the profile image clipped to a circle, or the prototype's `profileArt`: a cream 7% disc with the honey pressure curve and its honey 28% to 0 area), name `body` 19 px cream, specs "36 g in 30 s at 93°" latte `small` (Fraunces only for numbers: use `Numeral` at 17 px), a honey sparkline on desktop; the profile in use carries the cream dot; hairline separators. Row actions (favourite, select, duplicate, delete, reorder by drag) as today, revealed by a `GlyphButton` "more" on the row (popover on desktop, sheet on phones). Sortable drag styles in `profiles.css` lose `ring-primary` and `shadow-md` (selected item: glass fill).
- **Editor**: art 120 px centred at the top (tap to change the picture: `ProfilePicture`); name in `title` (editable in place, a `faint` baseline appears on focus); description latte below; the words "Duplicate", "Export", "Delete" centred under it. Summary line "93° 36 g in about 58 s" with Numerals. The profile curve (`ProfileCurve`) full column width: honey line 2 px, honey area 28% to 0, phase boundaries as `hair` verticals, phase names latte `axis`, no frame. Phases as the `Tabs` word row (Pump, Bloom, Pump, "Add phase"), then the phase's fields as `Field` rows. Save: one solid Capsule centred in a sticky bottom band (opaque ground, `hair` line on top), "Save as new" word next to it; "Saved" latte caption after saving.
- **New profile** (`/profiles/new`): same editor with the name field focused.

### 7.3 Shots: History, Analyzer, Statistics (group D)

- **History** (`/history`, 640 column): count and the search field centred at the top (glass-soft field with a search glyph), sort and filter as `Choice` word rows. Day labels latte `small`, centred. Each shot row: left "07:48, Classic 9 bar" latte `small` over figures "28 s 36.4 g" (`figure-sm` Numerals, units on the baseline), rating as five 6 px dots (cream filled / `hair`), a latte sparkline right; hairline separators. Open row: the compact `RecorderChart`, notes in a glass-soft `TextArea`, actions as words (Analyze, Export, Upload to Visualizer, Delete in coral). Bulk delete behind `ConfirmDeleteModal` (v3 Dialog).
- **Analyzer** (`/analyzer`, `/analyzer/:source/:id`, 1120 column): keep all logic; re-skin. Library and action bars become centred rows of words and glyphs (no dropdown chrome, no badges: sources as latte words "Machine", "Browser", "View"); the empty state uses `EmptyState` with the BloomMark; the chart uses the v3 series (7.4); tables lose zebra and borders, gain 1 px `hair` row separators, header row latte `small`, numbers in Numerals; tooltips deep. FontAwesome icons may stay where no Glyph exists, coloured `currentColor` (latte), 16 px. `ShotDetailsCard`/`ShotMetricCards` lose card surfaces (`--app-glass-surface-*` already flattened by A).
- **Statistics** (`/statistics`, `/statistics/:sourceAlias/:profileName`, 1120 column): toolbar centred as one row of words and glyphs (play glyph = "Build", restart glyph = "Reset"); summary numbers as a centred row of figures with latte labels under them (no tiles); trend chart in v3 series colours (duration cream, water latte, shots honey bars at 60%); the activity heatmap in cream at 0 / 12 / 25 / 45 / 70% steps on ground with sage for "good" days if the data has it; tables as in the analyzer.

### 7.4 Chart colours for the analyzer and statistics (group A sets the variables in `style.css`, group D removes hex from its files)

| Variable group | Value |
|---|---|
| pressure, target pressure | text and anchor `#F6E8D8` (targets dashed by the chart code) |
| flow, target flow | text `#F0DCC8`, anchor `#C39E8A` (cream 55% on ground) |
| weight, weight det. | `#F8D38A` (honey) |
| weight flow | text `#F8D38A`, anchor `#C4925F` (honey 55%) |
| temperature, target temperature | text `#F0DCC8`, anchor `#D0AE99` (latte 70%) |
| puck flow | `#CDE3B2` (sage) |
| puck resistance | `#FFC3B0` (coral) |
| liquid resistance | text `#FFC3B0`, anchor `#C88974` (coral 55%) |
| predicted stop | `#FFC3B0`; info `#F0DCC8`; warning `#F8D38A`, strong `#F8D38A` |
| phase line | `rgba(246,232,216,0.22)`; stop label `#FFC3B0` |
| brew-by-time / weight labels | bg `transparent`, text latte / cream |
| notes taste | bitter `#F0DCC8`, balanced `#CDE3B2`, sour `#F8D38A` |
| hover tooltip | bg `#5A2813`, border `#5A2813`, text `#F6E8D8` |
| statistics trend | duration `#F6E8D8`, water `#F0DCC8`, shots `#F8D38A`, axis tick `#F0DCC8`, grid transparent, tooltip bg `#5A2813` |
| statistics summary | shots `#F8D38A`, water `#F0DCC8`, duration `#F6E8D8`, surfaces transparent |
| app card and glass surfaces | transparent, no border, no shadow, no filter |
| source badges | bg transparent, text `#F0DCC8` |

daisyUI theme (still loaded for the analyzer, statistics and app screens): `color-scheme: dark`; base-100 `#84432A`, base-200 `#8D5038`, base-300 `#9D6750`, base-content `#F6E8D8`; primary `#F6E8D8` / content `#5A2813`; secondary `#F0DCC8` / `#5A2813`; accent `#F8D38A` / `#5A2813`; neutral `#5A2813` / `#F6E8D8`; info `#F0DCC8`; success `#CDE3B2`; warning `#F8D38A`; error `#FFC3B0` (all contents `#5A2813`). Legacy overrides at the end of `style.css`: `.btn` = latte word with glass on press, `.btn-primary` = solid cream capsule with deep text, `.toggle` as the v3 Toggle, `.tab-active::after` = the 4 px cream dot, `.input/.select/.textarea` = glass-soft with the `faint` baseline, `.table` rows with `hair` separators, `.badge` = latte `small` text, `.tooltip-portal` deep.

### 7.5 Settings (group E)

One centred 640 column for every tab; the left `SettingsIndex` goes. Under the shell header: the tab words General, Machine, Calibration, Scales, Plugins, System as a centred `Tabs variant='nav'` row (wraps to two centred lines under 600 px rather than scrolling sideways; if it still does not fit at 320 px, scroll with soft edge fades). Routes `/settings/:tab` unchanged; `/ota`, `/scales`, `/pidtune`, `/dashboard-settings` redirects unchanged.

- Sections: `section` title (Fraunces 24 cream), optional latte help line, then `Field` rows (label and help left, control right on desktop; stacked under 600 px); 48 px between sections, a 1 px `hair` line between sections, no lines between rows.
- Save bar: sticky at the bottom (above the bottom band on phones), opaque ground with a `hair` top line, one solid "Save" Capsule centred, "Saved" or the error as a latte or coral caption next to it, "Restart needed" honey.
- **General**: display brightness, standby, theme of the screen (the device's `themeMode`, keep), start mode, startup profile, flush time, language.
- **Machine**: configuration preset (`MachineProfileControl`), heating and pump fields, physical buttons, heater coordination, cleaning (`CleaningSection`).
- **Calibration**: PID autotune (`req:autotune-start`, the only machine action here: keep its confirm dialog), pump flow calibration (`PumpFlowCalibration`: its log and results as rows, the progress as a v3 `Ruler`), scale factors.
- **Scales** (`/settings/bluetooth`, `BluetoothTab.jsx`): the connected scale as one row (name, battery, "Forget" word); "Scan" word; found scales as rows; Smart Dose settings (`SmartDoseSettings.jsx`) below.
- **Plugins** (`PluginsTab.jsx`, `PluginCard.jsx`): Home Assistant (MQTT host, port, user, password, topic), HomeKit (with its pairing image on a cream 7% disc), visualizer and the others: each plugin a section whose title row carries its Toggle; fields appear under it when on. No cards.
- **System**: update channel `Choice`, display and controller firmware rows with "Up to date" latte or "Update" Capsule, release notes (`PatchNotes.jsx` as a `Sheet`/`Dialog` with `Markdown` in cream and latte), hardware, controller link, storage and memory rows, settings file Export / Import words, core dump, `Credits` at the bottom centred (latte, inline links).
- OTA progress: the prototype's progress capsule (300 x 76, glass 10% with a glass 22% fill and the percentage in Fraunces 36) centred in a Dialog that cannot be dismissed while flashing.

### 7.6 Setup wizard (group E)

Bare shell, centred 520 column. Step indicator: four dots 6 px (`hair` done, cream current, `faint` future) with the step names as latte words under them on desktop only, plus "Step 2 of 4" visually hidden. Each step: `title` question centred, one latte line, the fields, one solid Capsule "Continue" centred, "Skip setup" as a latte word top right of the column (centred under the dots on phones). Test step: a small Stage (`Instrument` wrapper, S 320) with the live arcs and the boiler hero, the result lines as rows with check or alert glyphs. Wi-Fi step: networks as `ListRow`s with the wifi glyph and a lock glyph, password field, the QR note in latte.

### 7.7 Other routes

- 404 (group A): BloomMark 96, "404" `hero` in `travel`, one line, "Back to the machine" word.
- `/app-settings` and the Capacitor screens (`src/app/*.jsx`, group E): same rules as Settings; only restyle, no behaviour change. They are not in the firmware bundle's hot path but must not look broken.
- `/_ui` gallery (group A, dev only).

---

## 8. Contracts that must not change

- `/ws` messages and REST endpoints are byte-identical (the GaggiMate HACS Home Assistant integration depends on them). Pages may only use what they already send: `req:change-mode`, `req:process:activate`, `req:process:clear`, `req:flush:start`, `req:scale:tare`, `req:profiles:{list,load,save,select,delete,reorder}`, `req:history:*`, `req:ota-settings`, `req:ota-start`, `req:autotune-start`, `req:setup:test:*`, `req:wifi:scan`, `req:smart-dose:*`, `req:brew:confirm:cancel`, `req:mahlkonig:status`, and the REST paths `/api/settings`, `/api/history/*`, `/api/scales/*`, `/api/machine-profiles`, `/api/core-dump`. No new message types, no new fields, no renamed ones. `src/services/*`, `src/utils/*`, `useDashboardState.js`, `useShotData.js`, the parsers and the analyzer services stay as they are (bug fixes only, called out separately).
- The ready rule used by the web (Start allowed): `|current - target| <= 1.5 °C` and the system state is ready, the same band as the display spec (v3.3). It is a web-side gate only; the physical brew switch and Home Assistant are unaffected. If the display firmware lands a different band, use the same constant (look in `src/display/ui/anita/ViewModel.*`).
- Routes and redirects in `src/index.jsx` unchanged.
- i18n: every visible string and aria-label through Lingui (`useLingui().t`, `<Trans>`, `msg`), reusing existing msgids when the wording is the same. Implementers do **not** run `npm run i18n:extract` (it rewrites every catalog with `--clean` and would collide between groups); group A runs it once in the integration step. New strings are short; prefer glyphs plus aria-labels over visible words.
- Never write em dashes (code comments included).
- No Undo affordances anywhere.

---

## 9. File ownership (parallel work)

Order: **A lands first** (A1 below), then B, C, D and E work in parallel on disjoint files, then **A2** integrates. Shared files belong only to A. If B to E need something in a shared file, they ask A (or add a local component inside their own folder and note it for A2). Nobody edits another group's files, `src/locales/*`, `package.json` or `vite.config.js`.

### Group A: foundation (A1 first, A2 at the end)

A1:
- `web/index.html`
- `web/public/app.webmanifest`
- `web/src/style.css`
- `web/src/assets/fonts/FrauncesSoft-Regular.woff2` (unchanged), `web/src/assets/fonts/Nunito-Regular.woff2` (new), `web/src/assets/fonts/Nunito-Medium.woff2` (delete), `web/src/assets/fonts/Nunito-SemiBold.woff2` (keep until A2), `web/src/assets/fonts/README.md`
- `web/src/ui/tokens.css`, `web/src/ui/tokens.js`, `web/src/ui/ui.css`
- `web/src/ui/Glyph.jsx`, `web/src/ui/Numeral.jsx`, `web/src/ui/Controls.jsx`, `web/src/ui/Tabs.jsx`, `web/src/ui/ListRow.jsx`, `web/src/ui/Ruler.jsx`, `web/src/ui/Field.jsx`, `web/src/ui/Dialog.jsx`, `web/src/ui/Popover.jsx`, `web/src/ui/States.jsx`, `web/src/ui/PageTitle.jsx`, `web/src/ui/SideArc.jsx`, `web/src/ui/Instrument.jsx`, `web/src/ui/RecorderChart.jsx`, `web/src/ui/chartTheme.js`, `web/src/ui/useMediaQuery.js`, `web/src/ui/index.js`, `web/src/ui/Gallery.jsx`, `web/src/ui/README.md`
- new: `web/src/ui/Stage.jsx`, `web/src/ui/bloom/bloom.js`, `web/src/ui/bloom/Bloom.jsx`, `web/src/ui/bloom/BloomMark.jsx`
- `web/src/ui/shell/AppShell.jsx`, `web/src/ui/shell/HeaderStatus.jsx`, `web/src/ui/shell/useHeaderStatus.js`, `web/src/ui/shell/Credits.jsx`
- `web/src/components/GmLogoIcon.jsx`, `web/src/components/Tooltip.jsx`
- `web/src/pages/_404.jsx`
- `web/src/index.jsx` (only if a route-level change is needed; none is planned)
- the mock and screenshot tools: copy `scratchpad/web-v3/mock-backend.mjs`, `shot.mjs`, `jobs.py` to `web/scripts/dev-mock/` (dev only, not in the bundle) so they survive the session.

A1 is done when: build passes, every route renders on rust with no light surface left (check all baseline routes at 1440 and 390), `/_ui` shows every primitive, the Bloom runs in the gallery in all states and stops under reduced motion, and the Stage places text on the measured baselines.

A2 (after B to E): delete the old token aliases (section 2.4) and old type tokens once `grep -rE "text-(ink|roast|rust|haze|scale|grad)|bg-(paper|porcelain|well|press)|--am-(paper|porcelain|well|press|ink|roast|haze|grad|scale|caramel|rust)\b" web/src` is empty; delete `Nunito-SemiBold.woff2` if nothing requests 600 or more; run `npm run i18n:extract`; delete dead code if B removed its users (`web/src/utils/panelDefinitions.js`, `web/src/components/ConfirmButton.jsx`, `OverviewChart.jsx`, `TabBar.jsx`, `VisualizerUploadModal.jsx`, `Chart.jsx`, `ExtendedProfileChart.jsx`, `ProcessProfileChart.jsx`, `SmartDoseControl.jsx`, `SmartDoseMeasurement.jsx`, `SmartDoseModeSelector.jsx`, `WarningIcon.jsx`, `SkeletonBlock.jsx`, `Tooltip.jsx`, `components/MachineProfileControl.jsx`, `components/MachineProfileFields.jsx`, each only after a grep shows no importer); final build, lint, tests, full screenshot set into `docs/design/impl/web-v3/final/`.

### Group B: Home, the machine

- `web/src/pages/Home/index.jsx`, `MachinePanel.jsx` (split it: suggested new files in the same folder `Stage*.jsx` per view, `ModeMenu.jsx`, `StandbyView.jsx`, `useStageState.js`), `ShotColumn.jsx`, `StatusLines.jsx`, `ProfilePicker.jsx`, `SmartDosePanel.jsx`, `BrewConfirmHost.jsx`, `BrewConfirmModal.jsx`, `format.js`, `utils.js`, `useShotData.js` (read-only use; change only if a view needs a derived value), `useDashboardState.js` (no behaviour change)
- dead files B deletes: `web/src/pages/Home/cards/*` (8 files), `Adjuster.jsx`, `FlushButton.jsx`, `ModeTab.jsx`, `TargetToggle.jsx` (verify no importer first)

### Group C: Profiles

- `web/src/pages/ProfileList/index.jsx`, `web/src/pages/ProfileList/TclConverter.js`, `web/src/pages/ProfileList/utils.js`
- `web/src/pages/ProfileEdit/index.jsx`, `web/src/pages/ProfileEdit/profilePhases.js`
- `web/src/ui/profiles/ProfilesPage.jsx`, `ProfileListPane.jsx`, `ProfileEditor.jsx`, `PhaseFields.jsx`, `FigureEdit.jsx`, `ProfileCurve.jsx`, `ProfilePicture.jsx`, `ConfirmDialog.jsx`, `profileModel.js`, `useProfileActions.js`, `profiles.css`
- new (optional): `web/src/ui/profiles/ProfileArt.jsx` (the circle art; B may import it read-only for the Home profile picker)

### Group D: History, Analyzer, Statistics

- `web/src/pages/ShotHistory/*` (`index.jsx`, `ShotRow.jsx`, `ConfirmDeleteModal.jsx`, `VisualizerUploadDialog.jsx`, `exportShot.js`, `shotView.js`, `useShotNotes.js`, `utils.js`, `parseBinaryIndex.js` and `parseBinaryShot.js` read-only)
- `web/src/pages/ShotAnalyzer/**` (all 139 files, including its `.css` files and `shotChart/constants.js`, `shotChart/helpers/chartTheme.js`)
- `web/src/pages/Statistics/**` (including `StatisticsToolbar.css`, `StatisticsSearchHelp.css`, `TrendChart.jsx`, `ActivityHeatmap.jsx`)
- `web/src/components/CardTitle.jsx`, `web/src/components/Spinner.jsx`

### Group E: Settings, Setup wizard, app screens

- `web/src/pages/Settings/**` (`index.jsx`, `PatchNotes.jsx`, `PluginCard.jsx`, `settingsForm.js`, `SmartDoseSettings.jsx`, `tabs/*.jsx` (9 files))
- `web/src/ui/settings/*` (`SettingsNav.jsx`, `parts.jsx`, `MachineProfileControl.jsx`, `MachineProfileFields.jsx`, `PumpFlowCalibration.jsx`)
- `web/src/pages/SetupWizard/*` (`index.jsx`, `InfoNote.jsx`, `MachineStep.jsx`, `PluginsStep.jsx`, `TestStep.jsx`, `WifiStep.jsx`, `machinePresets.js`, `setupState.js`)
- `web/src/components/PumpFlowCalibration/*`, `web/src/components/Markdown.jsx`, `web/src/components/skeletons/SettingsSkeletons.jsx`, `web/src/components/Card.jsx`, `web/src/components/PageHeader.jsx`, `web/src/components/PageLayout.jsx`, `web/src/components/LanguageSelect.jsx`
- `web/src/app/AppSettings.jsx`, `ConnectionGate.jsx`, `FirmwareWarning.jsx`, `MachineSetup.jsx`, `MachineSwitcher.jsx`, `Notice.jsx` (markup only; the `.js` files in `src/app/` are logic and stay)

Read-only for everyone: `web/src/services/*`, `web/src/utils/*`, `web/src/data/*`, `web/src/config/*`, `web/src/hooks/*`, `web/src/mocks/*`, `web/test/*`.

---

## 10. How each group verifies (before saying done)

1. `npm run build` in `web/` passes; `npx eslint src` has no new errors; `node --test test/` 26 pass.
2. Screenshots of its routes at 1440x900 and 390x844 with the mock (`jobs.py` names: B `machine*`; C `profiles profile-editor profile-new`; D `history analyzer statistics`; E `settings-* setup`), saved to `docs/design/impl/web-v3/<group-letter>/`, compared against `baseline/`. Also 360x780 for B and E. `document.documentElement.scrollWidth - innerWidth` must be 0 on every route (no sideways scroll).
3. Keyboard pass: Tab through the page, every control shows the honey focus ring, Escape closes dialogs and the Home menu.
4. Reduced motion (`reducedMotion: true` in a job): bloom still, no slides.
5. Contrast: no text below the 2.3 table; any new colour pairing measured with `scratchpad/contrast.py` or the formula in section 2.3.
6. Interaction only against the mock (writes are ignored there). Never against anitamate.local.
7. Grep its own files for hex colours (`#[0-9a-fA-F]{6}`) and old token names; none left except in chart constants that must be hex (use `COLORS`/`SERIES`).

## 11. Open points for the owner (do not block implementation)

1. Home landing when the machine is already on: the current mode's screen (plan) or always the menu (the panel's hub). The plan lands on the mode screen because the web is usually opened to do one thing; power on from standby lands in the menu as on the panel.
2. Desktop Profiles lose the list-plus-editor split view for one centred column (plan). Alternative: the split kept, centred as a pair, at 1440 only.
3. The header mark: the static Bloom (plan) instead of the black-ring bean logo, which stays as the favicon and app icon.
4. Done verdict words need a shot time window; GaggiMate profiles do not carry one, so the web says "Done" unless a target time exists (window = target time minus 3 s to plus 4 s, as the prototype's profiles).
