# src/ui: the "Manometer" foundation

Everything a page needs to look like `docs/design/final/png/web-*.png`. The spec is
`docs/design/final/spec.md`; where this file and the spec disagree, the spec wins.

See every primitive live: `npm run dev`, then open `/_ui` (dev builds only, stripped from
production). Source: `Gallery.jsx`, which doubles as a copy-paste reference.

## Rules for page agents

1. **New UI never uses daisyUI.** No `btn`, `card`, `input`, `select`, `tabs`, `badge`, `modal`,
   `loading`, `alert`, `table-zebra`, no FontAwesome. Use the primitives below plus Tailwind
   utilities built on the tokens (`text-ink`, `font-display`, `text-h1`, `desk:` ...). daisyUI is
   still loaded (theme `anitamate`, mapped onto the tokens) only so the not-yet-rebuilt pages render.
   When the last legacy page is gone, delete the daisyUI block and the legacy overrides at the end of
   `src/style.css`.
2. **No boxes.** No cards, borders around content, shadows, gradients, translucent scrims or rounded
   panels. Radii exist only on inputs (12), the notes field (12), pills (height / 2) and the switch
   (14). Hierarchy comes from Fraunces vs Nunito, size and space.
3. **Rust is the mark** and nothing else: setpoint index, selected item, primary control ring,
   active nav word, fault dashes and the "!" glyph, destructive links. Never a fill, never a second
   red. Haze is for units only. Every caption that drives an action is Nunito 600 in roast or ink.
4. **Numbers are figures.** Every number the user reads is a `Numeral` (or `Pair`), Fraunces in fixed
   digit cells with a haze unit. Never type `36 g` as plain text in a page, except inside running
   sentences in Nunito (legend, help text) where it is copy.
5. **Copy:** sentence case, no all-caps, no letter-spaced eyebrows, no em dashes, no middle-dot
   strings, no arrows on buttons. Error headlines have a verb ("The history could not be loaded").
   The "|" separator appears only in the live hero pair.
6. **Translations:** every visible string and every aria-label through Lingui
   (`useLingui().t`, `<Trans>`, `msg`). Reuse existing msgids where the wording is the same. Run
   `npm run i18n:extract` after each page (it runs `--clean`).
7. **Motion:** only transform and opacity, ease-out, 140 to 320 ms, never `transition: all`, never
   `ease-in`, nothing on live values (arcs, numerals, charts). Press = scale .97 (the primitives do
   it). Every motion has a `prefers-reduced-motion` fallback (the primitives do it; copy the pattern
   for anything new). Hover styles only inside `@media (hover: hover) and (pointer: fine)`.
8. **Phones:** inputs at 16 px (the primitives are), hit areas of at least 44 px (circles, links,
   tabs and the switch extend theirs invisibly), `100dvh`, safe-area insets. The shell already pads
   `<main>` for the bottom nav.
9. **Logic stays where it is.** Keep using `services/*`, `hooks`, `utils/*`, `useDashboardState`,
   the parsers and the analyzer services unchanged. Pages only change JSX and markup.
10. **Chart.js only in lazy chunks.** Import `RecorderChart` from `./ui/RecorderChart.jsx` directly
    inside a page; never re-export it from an eagerly loaded module.

## Layout given by the shell

`src/ui/shell/AppShell.jsx` wraps every route (see `src/index.jsx`).

- Header: logo + "AnitaMate" (links to `/`), the words Machine / Profiles / Shots / Settings
  centred on desktop (min-width 900), live status on the right (scale name and weight, "No scale"
  link, tank level, "Reconnecting" while the WebSocket is down). Phone: logo + live weight; the four
  words sit in a fixed 76 px bottom band.
- Sections: `/` = Machine; `/profiles*` = Profiles; `/history`, `/analyzer*`, `/statistics*` =
  Shots; `/settings*`, `/dashboard-settings`, `/app-settings` = Settings. `/setup` and the forced
  setup wizard get a bare header (no nav, no status). `sectionOf(path)` is exported.
- **Shots pages:** the shell renders the "Shots" title and the History / Analyzer / Statistics words
  (`ShotsNav`) above these three routes. Pages there start with their content, no h1.
- `<main>` padding: 28 px top and 24 px gutters on phones (plus room for the bottom nav); 48 px top
  and 64 px gutters on desktop. Pages set their own max widths (`max-w-text` = 640 for settings,
  `max-w-form` = 520 for phone forms and the wizard).
- Route change between sections fades `<main>` in (opacity, 140 ms). Do not add page transitions.
- App (Capacitor) builds add a row under the header with the machine switcher and an "App settings"
  link.
- `src/ui/shell/Credits.jsx` (GaggiMate / Caffinnova credit, GitHub, Discord) is not placed by the
  shell: Settings > System shows it.

## Tokens

CSS variables live in `tokens.css` (`--am-*`); Tailwind utilities map onto them. `tokens.js`
mirrors the values for canvas code (`COLORS`, `SERIES`, `STROKES`, `FONTS`, `MOTION`).

### Colours

| Token     | Hex     | Tailwind                | Use                                       |
| --------- | ------- | ----------------------- | ----------------------------------------- |
| paper     | #F7EFE6 | `bg-paper`              | page ground                               |
| porcelain | #FBF8F2 | `bg-porcelain`          | hovered row, open sheet, popover          |
| well      | #EDE5D9 | `bg-well`               | input and notes fill                      |
| press     | #E6DBCE | `bg-press`              | pressed fill inside an outline control    |
| ink       | #292019 | `text-ink`              | text, numerals, glyphs, weight trace      |
| roast     | #5A493A | `text-roast`            | secondary text, captions, links, pressure |
| haze      | #8C7D6B | `text-haze`             | units only                                |
| grad      | #CEBEAD | `text-grad` / `bg-grad` | tracks, baselines, separators, disabled   |
| scale     | #AD9A84 | `text-scale`            | graduations, secondary rings, flow        |
| caramel   | #AD7942 | `text-caramel`          | temperature arc and trace, focus ring     |
| rust      | #8C3D21 | `text-rust`             | the mark (see rule 3)                     |
| cream     | #F7E7D6 | `text-cream`            | logo bean only                            |
| sage      | #6B7D63 | `bg-sage`               | "connected" dot only                      |

`--am-link-underline` (35% roast) is the only translucent colour.

### Type

Families: `font-display` (Fraunces Soft, numerals, titles, names), `font-sans` (Nunito, the
default: 500 for body, 600 for labels). Only weights 500 and 600 exist; `font-bold` renders 600.

| Class                                   | Size / line                      | Use                                                 |
| --------------------------------------- | -------------------------------- | --------------------------------------------------- |
| `text-hero`                             | 92 / 1                           | live pair, desktop                                  |
| `text-hero-sm`                          | 76 / 1                           | phone single hero value                             |
| `text-pair-sm`                          | 56 / 1                           | phone live pair                                     |
| `text-arc` / `text-arc-sm`              | 34 / 22                          | arc-end values                                      |
| `text-h1` / `text-h1-lg` / `text-h1-sm` | 40 / 44 / 36, line 1.05, -0.01em | page title, editor name, phone                      |
| `text-h2` / `text-h2-sm`                | 26 / 22                          | "This shot", "Last shot"                            |
| `text-h3`                               | 21 / 1.2                         | "Earlier", settings sections                        |
| `text-figure` / `text-figure-sm`        | 26 / 19                          | list figures                                        |
| `text-body`                             | 16 / 1.5                         | body (Nunito 500)                                   |
| `text-label`                            | 16 / 1.25, 600                   | field names, mode words                             |
| `text-link`                             | 15, 600                          | text links                                          |
| `text-caption`                          | 14 / 1.35, 600                   | group names, dates; add `font-medium` for help text |
| `text-axis`                             | 12, 600                          | chart axes                                          |
| `text-wordmark` / `-sm`                 | 25 / 22                          | the wordmark                                        |

h1 to h3 default to Fraunces 400. Combine with `font-display` when the element is not a heading.

### Strokes, radii, layout, motion

- Strokes (px): track 2, value 4, graduation 2, index 4, fault 3, primary ring 2, secondary ring 1.5,
  glyph 2, baseline 1.5, link underline 1.5 (`--am-stroke-*`, `STROKES`). The desktop instrument
  scales arc strokes by 1.25.
- Radii: `rounded-input` 12, `rounded-switch` 14, `rounded-pill` 22.
- Spacing: Tailwind's 4 px scale (4, 8, 12, 16, 24, 32, 48, 64 = `1, 2, 3, 4, 6, 8, 12, 16`).
  `px-gutter` (24), `px-gutter-desk` (64), `pb-bottom-nav` (76). Breakpoint `desk:` = 900 px.
  Containers `max-w-text` 640, `max-w-form` 520.
- Motion: `ease-out` = cubic-bezier(0.23, 1, 0.32, 1), `ease-in-out` = (0.77, 0, 0.175, 1),
  `ease-drawer` = (0.32, 0.72, 0, 1). Durations: `--am-dur-press` 160, `--am-dur-route` 140,
  `--am-dur-hover` 150, `--am-dur-popover` 180, `--am-dur-modal-in` 200, `--am-dur-modal-out` 140,
  `--am-dur-index` 220, `--am-dur-sheet-in` 320, `--am-dur-sheet-out` 220. Use as
  `duration-(--am-dur-index)`. Under reduced motion the variables shrink to 120 / 0 ms and
  `--am-press-scale` becomes 1.

## Primitives

Import from `src/ui/index.js` (or the file itself). All are Preact function components.

### Numeral, Pair

```jsx
<Numeral value={92.6} decimals={1} unit='°C' className='text-arc' />
<Numeral value={36} unit='g' className='text-hero-sm' />
<Numeral value={null} unit='g' />                       // renders "-"
<Pair className='text-hero' items={[{ value: 24, unit: 's' }, { value: 31.2, decimals: 1, unit: 'g' }]} />
<Pair separator={false} className='text-figure' items={[{ value: 28, unit: 's' }, { value: 36.4, decimals: 1, unit: 'g' }]} />
```

Props: `value` (number, preformatted string or null), `decimals`, `unit`, `size` (px, when no
class fits), `as`, `className`, `style`, `label`. Pair: `items[{value, unit, decimals}]`,
`separator` (default true, only for the live hero), `size`, `className`. `formatFigure(value,
decimals)` formats the same way (dot decimal, as on the panel).

### SideArc, Instrument

```jsx
<Instrument
  radius={desk ? 300 : 166}
  left={{ value: temp, setpoint: targetTemp }} // boiler, 0..160 degC
  right={{ value: pressure, setpoint: phaseTarget ?? null, state: brewing ? 'ok' : 'idle' }}
  leftValue={
    <Numeral value={temp} decimals={1} unit='°C' className={desk ? 'text-arc' : 'text-arc-sm'} />
  }
  rightValue={
    <Numeral
      value={pressure}
      decimals={1}
      unit='bar'
      className={desk ? 'text-arc' : 'text-arc-sm'}
    />
  }
  contentClassName='pt-6'
>
  ...mode words, profile name, hero, ruler, controls...
</Instrument>
```

`SideArc` props: `side` ('left' temperature | 'right' pressure), `value`, `setpoint`, `min`, `max`
(defaults 0..160 and 0..12), `state` ('ok' | 'idle' | 'error'), `radius` (desktop 300, phone 166,
wizard test 140), `k` (stroke scale, default 1.25 at R >= 240), `tone`, `label` (aria; a translated
default like "Boiler 92.6 degrees, target 93" is built), `className`, `style`.
States: `ok` draws all layers; `idle` = graduations and track only (no value to show); `error` =
seven rust dashes (failed sensor). The value arc is not drawn at or below `min`. State is read from
where the value ends against the rust index; never recolour the arc. No animation on arcs.

`Instrument` props: `radius`, `left`, `right` (SideArc props), `leftValue`, `rightValue` (nodes at
the arcs' top ends: right-aligned 20 px left of the left end, 22 px right of the right end on
desktop, 8 px on phones), `valueSize` (room reserved above, default 34 / 22), `className`,
`contentClassName`. The box is exactly arcs-wide; children form a centred flex column that may
overflow sideways (the hero pair is wider than the chord at the arc ends). Helpers: `sideArcBox`,
`sideArcTop`, `arcScaleFor`.

### ActionCircle, Pill, TextLink

```jsx
<ActionCircle glyph='play' size={desk ? 80 : 64} ariaLabel={t`Start`} onClick={activate} />
<ActionCircle glyph='flush' kind='secondary' size={desk ? 56 : 44} label={t`Flush`} onClick={startFlush} />
<ActionCircle glyph='stop' label={t`Stop`} onClick={deactivate} />
<Pill onClick={save}>{t`Save`}</Pill>
<TextLink onClick={saveAsNew}>{t`Save as new`}</TextLink>
<TextLink tone='rust' onClick={confirmDelete}>{t`Delete`}</TextLink>
<TextLink href='/settings/bluetooth'>{t`No scale`}</TextLink>
```

ActionCircle: `glyph`, `kind` ('primary' rust 2 px | 'secondary' scale 1.5 px | 'quiet' grad),
`size` (ring diameter; defaults 76 / 56 / 44), `label` (visible caption, Nunito 600 16 roast),
`ariaLabel` (required without label), `disabled` (ring and glyph grad), `href`, `onClick`, `type`.
Pill: one per view (Save, Save changes, Continue, Brew anyway); `href`, `type`, `disabled`.
TextLink: `href` or button, `tone` ('roast' | 'rust' for destructive | 'ink'), `disabled`.

### Glyph

`<Glyph name='scale' size={22} strokeWidth={1.6} />`. Names: play, stop, check, plus, minus, close,
power, restart, steam, flush, adjust, next, back, save, saveNew, chevronDown, wifi, scale, cup,
update, water, bang (the "!" ring, 32 box), alert ("!" without ring). Colour = `currentColor`. Pass
`title` for a meaningful glyph, omit it for decoration. Add new glyphs to `Glyph.jsx` as 2 px line
art centred on the origin, never an icon font.

### Tabs, Choice

```jsx
<Tabs items={modes} value={mode} onChange={changeMode} ariaLabel={t`Mode`} className='gap-[34px]' />
<Tabs variant='nav' items={[{ value: 'history', href: '/history', label: t`History` }, ...]} value='history' />
<Choice items={[{ value: 'pressure', label: t`Pressure` }, { value: 'flow', label: t`Flow` }]} value={pump} onChange={setPump} className='gap-[22px]' />
```

Props: `items[{value, label, href?, disabled?, ariaLabel?, after?}]`, `value` (null = no index),
`onChange`, `variant` ('tabs' role=tablist | 'choice' role=radiogroup | 'nav' links with
aria-current), `ariaLabel`, `indexWidth` (16, nav 18), `indexOffset` (default puts the 3 px rust
index 12 px under the word), `className` (row gap / justify), `itemClassName`. Arrow keys move the
selection for tabs and choice. The index slides 220 ms and jumps under reduced motion.

### ListRow, Sparkline

```jsx
<ListRow href={`/profiles/${p.id}`} selected={p.id === currentId}
  trailing={<Sparkline points={curve} max={12} />}>
  <span className='font-display text-ink block truncate text-[22px] leading-[1.2]'>{p.label}</span>
  <Pair separator={false} className='text-figure-sm text-roast mt-1' items={[...]} />
</ListRow>
```

ListRow: `href` (a) / `onClick` (button) / neither (div), `selected` (4 x 22 rust index 18 px left of
the content; give the list ~20 px left padding so it is not clipped), `trailing`, `align` ('center'
| 'start'), `className`. 12 px vertical padding, porcelain on hover (fine pointers), no dividers.
The row bleeds 12 px on both sides so the hover fill does not hug the text.
Sparkline: `points` (y values or [x, y] pairs), `width` 86, `height` 34, `max`, `xMax`, `tone`
('roast' profiles | 'ink' history), `label`.

### Ruler

`<Ruler value={weight / target} width={300} phase={0.1} label={<Numeral value={36} unit='g' className='text-figure' />} ariaLabel={t`${w} of ${target} g`} />`

Props: `value` 0..1, `width` (desk 300), `ticks` ([.25, .5, .75]), `phase` (boundary mark),
`target` (rust end, default true), `k`, `label`, `ariaLabel` (makes it a progressbar), `className`.

### Field, Input, Select, TextArea, Toggle, Stepper

```jsx
<Field label={t`Standby after`} help={t`No activity on the machine`}>
  {id => <Input id={id} unit='min' inputMode='numeric' value={v} onInput={...} />}
</Field>
<Field label={t`Startup profile`}>{id => <Select id={id} width={240} options={opts} value={x} onChange={...} />}</Field>
<Field label={t`Home Assistant`} help={...}>{id => <Toggle id={id} checked={on} onChange={setOn} />}</Field>
<Field label={t`Target`}><Stepper value={9} unit='bar' step={0.5} min={0} max={12} decimals={1}
  onChange={setTarget} decrementLabel={t`Lower the target`} incrementLabel={t`Raise the target`} /></Field>
<TextArea placeholder={t`Notes`} value={notes} onInput={...} />
```

Field: `label`, `help`, `error` (rust sentence), `id`, `layout` ('row' | 'stack'), children or a
render function `(id, helpId) => control`. Row: label left, control right, 14 px vertical padding,
wraps under the label when narrow.
Input: `unit` (inside the field, haze), `width` (px or CSS), `invalid`, other props to `<input>`.
Select: `options[{value, label, disabled}]` or `<option>` children, `width`, `invalid`.
TextArea: well, radius 12, 16 px. Toggle: `checked`, `onChange(bool)`, `id`, `disabled`,
`ariaLabel`, `name` (adds a hidden "true"/"false" input for form posts).
Stepper: `value`, `unit`, `step`, `min`, `max`, `decimals`, `onChange(next)` or
`onDecrement` / `onIncrement` (for firmware raise/lower requests), labels, `size` (28), `minWidth`.

### Dialog, Sheet, Popover

```jsx
<Dialog open={confirm} onClose={() => setConfirm(false)} title={t`Brew anyway?`}>
  <InlineNotice tone='error'>{t`The water tank is low`}</InlineNotice>
  <div className='mt-8 flex items-center gap-6'>
    <Pill onClick={brewAnyway}>{t`Brew anyway`}</Pill>
    <TextLink onClick={() => setConfirm(false)}>{t`Back`}</TextLink>
  </div>
</Dialog>
<Sheet open={open} onClose={close} title={t`Favourites`}>...</Sheet>
<Popover open={open} onClose={close} anchor={triggerRef} ariaLabel={t`Favourites`}>...</Popover>
```

Dialog: native `<dialog>` (focus trap, Escape, inert page), opaque paper over the whole viewport,
440 px centred column, enter 200 ms (opacity + scale .96), exit 140 ms. Props `open`, `onClose`
(Escape / outside click; you flip `open`), `title`, `ariaLabel`, `dismissible`, `className`.
Sheet (phones): porcelain band from the bottom, 320 ms drawer curve in, 220 ms out; same props.
Popover (desktop): porcelain list anchored to `anchor` (a ref; give the trigger `aria-expanded`),
`placement`, 180 ms from the trigger, closes on Escape and outside pointer down.

### States

```jsx
<EmptyState title={t`No shots yet`} action={<TextLink href='/'>{t`Pull one`}</TextLink>}>{t`Shots appear here as soon as one finishes.`}</EmptyState>
<ErrorState title={t`The history could not be loaded`} action={<TextLink onClick={retry}>{t`Try again`}</TextLink>}>{...}</ErrorState>
<Loading />                                    // "Loading", shown after 300 ms, no spinner
<InlineNotice tone='error'>{t`The scale could not connect`}</InlineNotice>   // 'info' | 'warning' | 'error'
```

There is no toast in the app today, so there is no Toast primitive. Confirm results inline (a
caption next to the action, for example "Saved") instead of adding one.

### PageTitle

`<PageTitle title={t`Profiles`} actions={<TextLink href='/profiles/new'>{t`New profile`}</TextLink>} />`
Props: `title`, `actions` (links, baseline aligned right), `below` (sub-nav), `size` ('md' | 'lg' =
44 px editor name), `className`.

### RecorderChart, RecorderLegend (Chart.js, lazy pages only)

```jsx
import { RecorderChart, RecorderLegend } from '../../ui/RecorderChart.jsx';

<RecorderChart samples={samples} phases={phases} show={show} duration={36} live />
<RecorderLegend show={show} flow onToggle={k => setShow(s => ({ ...s, [k]: !s[k] }))} />
<RecorderChart samples={samples} phases={phases} size='compact' />   // phone, history rows
```

RecorderChart: `samples[{t (s), pressure, weight, flow, temperature}]`, `phases[{t, name}]`,
`ghost` (previous shot, grad dashed), `show` ({pressure, weight, temperature: true, flow: false}),
`duration` (min span, default 30; grows to fit), `weightMax` (default fits the data, min 40, steps of
20), `temperatureRange` ([80, 100]), `live` (now hairline + porcelain end dot), `size` ('full' |
'compact'), `height` (plot px: 240 / 96), `ariaLabel`, `className`. Pressure axis left (bar, roast,
ticks every 1, labels 3/6/9/12; compact 6/12), weight axis right (g, ink), time ruler with 1 s ticks
and labels every 10 s, phase marks and names on the baseline, no frame, no grid, `animation: false`.
Flow shares the left axis. Convert machine history (`machine.value.history`, Date timestamps) or
parsed `.slog` samples to seconds from the shot start before passing them.
RecorderLegend: the legend as a sentence; coloured words toggle series (`aria-pressed`).
`applyChartTheme()` (`chartTheme.js`) sets the Chart.js defaults (Nunito 600 12 roast, no grid,
porcelain tooltips); legacy `components/Chart.jsx` already calls it. Call it again after
registering more Chart.js plugins.

### Hooks

`useIsDesktop()` (min-width 900), `useMediaQuery(query)`, `useReducedMotion()`. Shell status:
`useHeaderStatus()` in `shell/useHeaderStatus.js` returns `{connected, scale: {name, weight,
hardware} | null, tank: {percent} | {low} | null, update}`; `shortScaleName(bleName)` turns
"CFS-9002" into "Precisa".

## Files

- `tokens.css`: fonts, `--am-*` variables, Tailwind `@theme inline`, base styles.
- `ui.css`: primitive and shell styles (plain CSS classes `am-*`, no daisyUI).
- `tokens.js`, `Glyph.jsx`, `Numeral.jsx`, `SideArc.jsx`, `Instrument.jsx`, `Controls.jsx`,
  `Tabs.jsx`, `ListRow.jsx`, `Ruler.jsx`, `Field.jsx`, `Dialog.jsx`, `Popover.jsx`, `States.jsx`,
  `PageTitle.jsx`, `RecorderChart.jsx`, `chartTheme.js`, `useMediaQuery.js`, `index.js`.
- `shell/AppShell.jsx`, `shell/HeaderStatus.jsx`, `shell/useHeaderStatus.js`, `shell/Credits.jsx`.
- `Gallery.jsx`: the dev-only `/_ui` page.
- Fonts: `src/assets/fonts/*.woff2` (42 KB in total, see the README there).
