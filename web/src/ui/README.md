# src/ui: the v3 "minimal" primitives

The web in the display's language (plan: `docs/design/impl/web-v3/plan.md`; source of truth: the
display spec `docs/design/v2/spec.md` "v3 Minimal" and the built prototype
`docs/design/v2/prototype/index.html`). Every piece is on the dev gallery at `/_ui` (dev builds).

Five rules for every page:

1. **Centred.** One centred column at 390 and at 1440 (the shell gives it). No left index columns,
   no two-column dashboards.
2. **Few words.** If a glyph, a number or position says it, drop the sentence.
3. **No boxes.** No card backgrounds, no borders around groups, no shadows. Glass (cream 6 to 14 %)
   only while pressed, hovered or selected, and as an input's field.
4. **One solid cream thing per view**: the main action (`Disc` or `Capsule`). Everything else is a
   bare word, a bare glyph, or glass.
5. **Hairlines only**: 1 px separators, 1.5 px lines, 2 px max.

## Tokens (`tokens.css`, mirrored in `tokens.js`)

| Tailwind                           | Value                           | Use                                                                 |
| ---------------------------------- | ------------------------------- | ------------------------------------------------------------------- |
| `bg-ground`, `bg-copper`, `bg-rim` | `#84432A`, `#8C4A2C`, `#6A3018` | the page ground (a fixed radial gradient behind everything)         |
| `bg-deep`                          | `#5A2813`                       | dialogs, sheets, popovers, tooltips; text and glyphs on solid cream |
| `text-cream`                       | `#F6E8D8`                       | text, numerals, glyphs, arcs, the solid control                     |
| `text-latte`                       | `#F0DCC8`                       | secondary text, units, help, inactive words (never dim cream)       |
| `text-honey`                       | `#F8D38A`                       | the one accent: toward a target, warnings, focus                    |
| `text-sage`                        | `#CDE3B2`                       | ready, good, inside the time window                                 |
| `text-coral`                       | `#FFC3B0`                       | slow, errors: 17 px and up only                                     |
| `bg-glass`, `bg-glass-soft`        | cream 14 %, 8 %                 | pressed, selected / input fill, hover                               |
| `bg-hair`, `border-hair`           | cream 22 %                      | 1 px separators                                                     |
| `bg-line`                          | cream 35 %                      | pair divider, inline link underline, chart baseline                 |
| `text-faint`                       | cream 60 %                      | non-text only: status glyphs at rest, input baseline                |
| `text-travel`                      | cream 72 %                      | the travelling hero numeral (24 px and up only)                     |

Contrast (WCAG, worst case on copper): cream 5.57, latte 5.04, honey 4.69, sage 4.86, coral 4.37
(large text only). Never put small text at reduced opacity.

Type (`text-*` sets size and line height only; add `font-display` for Fraunces). Phone values
under 600 px apply by themselves:

| Token            | Desktop / phone         | Font     | Use                                                   |
| ---------------- | ----------------------- | -------- | ----------------------------------------------------- |
| `text-hero`      | 120 / 96 (84 under 360) | Fraunces | the one big number                                    |
| `text-pair`      | 64 / 52                 | Fraunces | "27 s │ 31.0 g"                                       |
| `text-figure`    | 36 / 30                 | Fraunces | list and statistics figures                           |
| `text-figure-sm` | 26 / 22                 | Fraunces | secondary figures in rows                             |
| `text-title`     | 40 / 32                 | Fraunces | content titles (a profile's name, the setup question) |
| `text-section`   | 24 / 22                 | Fraunces | section names                                         |
| `text-wordmark`  | 24 / 22                 | Fraunces | "AnitaMate"                                           |
| `text-name`      | 22 / 20                 | Nunito   | the screen word, the profile name on Home             |
| `text-lead`      | 20 / 18                 | Nunito   | the line under the hero (the plan's `line` token)     |
| `text-body`      | 17                      | Nunito   | labels, list text, sentences                          |
| `text-small`     | 16                      | Nunito   | help, captions, dates, nav words                      |
| `text-axis`      | 13                      | Nunito   | chart axes and phase names only                       |

Every word is Nunito 400. Nothing bold, no all caps, no letter spacing, no em dashes.

The old "Manometer" names (`text-ink`, `bg-paper`, `text-h1` ...) are gone; only the v3 names
above exist.

`tokens.js`: `COLORS`, `OPAQUE` (translucent recipes flattened on the
ground, for canvas), `SERIES` and `SERIES_STROKE` (chart colours and strokes), `STROKES`, `FONTS`,
`BASELINE` (Fraunces 0.8615 em, Nunito 0.829 em), `MOTION`, `READY_BAND` (1.5 °C), `BLOOM`,
`prefersReducedMotion()`.

Layout: page columns `--am-page-text` 640 (machine, profiles, history, settings), `-form` 520
(setup), `-wide` 1120 (analyzer, statistics). Breakpoints: `sm:` 600 (the bottom band lives
below), `desk:` 900. Gutters 24 phone, 48 desktop. Hit areas at least 44 px.

Focus: `:focus-visible` is a 2 px honey outline, 3 px out, everywhere. Never remove it without a
replacement.

## Primitives (`import { ... } from '../ui/index.js'`)

### Numerals

```jsx
<Numeral value={93} deg className='text-hero' />                  // hairline degree ring
<Numeral value={61} deg dim className='text-hero' />              // travelling: cream 72 %
<Numeral value={36.4} decimals={1} unit='g' className='text-figure' />
<Pair className='text-pair' items={[{ value: 27, unit: 's', className: 'text-sage' },
                                    { value: 31, decimals: 1, unit: 'g' }]} />
<Pair separator={false} className='text-figure-sm' items={[...]} />
```

`Numeral` props: `value`, `decimals`, `unit`, `deg`, `dim`, `size` (px), `unitScale` (0.28),
`unitSize` (px), `as`, `className`, `label`. Units are latte Nunito 400 at 0.28 x the numeral (min
13 px), on the numerals' baseline; units with a descender ("g") are lifted. `Pair` with the
divider uses 20 / 16 px units; `items[].className` colours one figure.

### Controls

```jsx
<Disc glyph='play' label={t`Start`} onClick={start} />                  // solid cream
<Disc kind='stop' label={t`Stop`} onClick={stop} />                     // glass + outlined square
<Disc kind='glass' label={t`Heating`} hint={t`Ready at 93°`} />       // heating (round 7): empty, the arc shows it
<Disc kind='progress' progress={0.62} label={t`Progress`} />
<Disc kind='progress' progress={0.4} queued label={t`Queued`} />        // honey core
<Disc kind='glass' glyph='power' label={t`Turn on`} />
<GlyphButton glyph='plus' label={t`Raise the target`} onClick={raise} />
<Capsule onClick={save}>{t`Save`}</Capsule>                            // the one solid action
<Capsule kind='glass'>{t`Import`}</Capsule>
<TextLink onClick={dup}>{t`Duplicate`}</TextLink>                       // latte word
<TextLink tone='danger'>{t`Delete`}</TextLink>                          // coral
<TextLink inline href='...'>...</TextLink>                              // inside a sentence
```

- `Disc` (= `ActionCircle`): `glyph`, `kind` (`solid` | `glass` | `stop` | `progress`; old
  `primary` = solid, `secondary` / `quiet` = glass), `progress` 0..1, `queued`, `size` (px; default
  72 desktop, 64 phone, 72 x k on the Stage), `label` (accessible name, never drawn), `ariaLabel`,
  `hint` (latte word under it on hover and focus), `disabled`, `href`, `onClick`.
- `GlyphButton`: `glyph`, `label` (required), `size` (26), `strokeWidth` (1.6), `tone` (`latte` |
  `cream` | `honey`), `pressed` (keeps the glass, sets aria-pressed), `disabled`, `href`, `onClick`.
- `Capsule` (= `Pill`): `kind` (`solid` | `glass`), `href`, `type`, `disabled`.
- `TextLink`: `tone` (`latte` | `cream` | `honey` | `danger`; old `roast` / `ink` / `rust` map to
  latte / cream / danger), `inline`, `href`, `disabled`.

### Glyph

`<Glyph name='wifi' size={18} strokeWidth={1.5} slashed title='...' />`. The prototype's 24-grid
hairline set: wifi, bt, slash, cupTop, jug, water, flush, grind, moon, info, power, chevL, chevR,
chevD, minus, plus, check, alert, play, stop, stopLine, restart, up, down, close, update; web
additions search, lock, more, star, starFilled, scale, adjust, save, saveNew, drag, trash, edit,
link, share; old names next, back, steam, cup, bang, chevronDown still resolve. The stroke is in
screen px at any size (default 1.6).

### Words and rows

- `Tabs` / `Choice`: `items`, `value`, `onChange`, `variant` (`tabs` | `choice` | `nav`),
  `ariaLabel`, `centered` (default true: centred and wrapping), `indexOffset`, `activation`.
  Latte words, the active one cream with a 4 px cream dot that slides under it.
- `ListRow`: `href` | `onClick`, `selected` (cream dot left of the content), `divider` (default
  true, none after the last row), `trailing`, `align`. 18 px vertical padding, glass-soft hover.
- `Sparkline`: `points`, `width`, `height`, `max`, `xMax`, `tone` (`latte` | `honey` | `cream`),
  `label`.
- `Ruler`: `value`, `width`, `ticks` ([]), `phase`, `target`, `label`, `ariaLabel`.

### Fields

`Field` (`label`, `help`, `error`, `id`, `layout` row | stack; label left and control right from
600 px), `Input` (`unit`, `width`, `invalid`; glass-soft with a faint baseline, honey on focus),
`Select` (`options`), `TextArea`, `Toggle` (`checked`, `onChange`), `Stepper` (− + GlyphButtons
around a Fraunces figure).

### Overlays and states

- `Dialog` (`open`, `onClose`, `title`, `dismissible`): deep 96 % over the page, centred 520
  column, centred Fraunces title. Put buttons in `<div className='am-dialog__actions'>`.
- `Sheet` (phones): deep band from the bottom with a handle. `Popover`: deep, radius 16.
- `EmptyState` (`title`, children, `action`, `mark`): BloomMark, title, one latte line, centred.
  `ErrorState`: honey alert glyph. `Loading`: three breathing dots after 300 ms. `InlineNotice`
  (`tone` info | warning | error): glyph plus text, no box.
- `PageTitle` (`title`, `visible`, `actions`, `below`): centred; the h1 is visually hidden unless
  `visible` (content titles).

## The Stage and the Bloom (Home)

```jsx
<Stage
  arcs={{
    left: { value: boiler, setpoint: 93, min: 20, max: 140, moving },
    right: { value: grams, setpoint: 36, min: 0, max: 45, moving: grams < 36, dashed: !scale },
  }}
  bloom={<Bloom state='shot' p={grams / target} swellKey={readyAt} holes={[pairRef]} />}
  role='progressbar' aria-valuenow={...}
>
  <StageText y={STAGE.top} className='text-latte'>Extraction</StageText>
  <StageText y={STAGE.name} size={22} className='text-cream'>{name}</StageText>
  <StageText y={STAGE.hero} font='display' size={120} min={84}>
    <span ref={heroRef}><Numeral value={93} deg /></span>
  </StageText>
  <StageSides left={{ glyph: 'minus', label: t`Lower`, onClick }} right={{ glyph: 'plus', ... }} />
  <StageDisc><Disc glyph='play' label={t`Start`} onClick={start} /></StageDisc>
</Stage>
```

- `Stage`: `size` (px, else responsive: 520 from 600 px wide and 760 tall, 480, phones
  min(100vw - 16, 480)), `arcs`, `bloom`, any `role` / `aria-*`. `--u` = one design unit in px.
- `StageText`: `y` (baseline in the 480 space), `x` (optional centre), `font` (`sans` |
  `display`), `size` (design units), `min` (px), `as`, `className`. The line box is placed with the
  measured baselines, so text sits exactly on the display's lines.
- `StageAt` (`x`, `y`): anything centred on a point. `StageDisc`: the disc at (240, 394).
  `StageSides` (`left`, `right`, `opacity`): the side glyphs at x 54 / 426 (70 / 410 under 360 px).
  `StageSwap` (`swapKey`): old words fade out 120 ms, then new ones fade in 200 ms. Never wrap the
  disc, the arcs or the Bloom in it.
- `STAGE`: the layout lines: status 42, top 80, name 152, hero 272, line 316, pair 328, disc 394,
  handle 454, sideX [54, 426], sideY 228, arcR 228.
- `Bloom`: `state` (`rest` | `heat` | `cool` | `shot` | `done` | `off`), `p` (openness target),
  `swellKey` (a change plays the ready swell), `holes` (refs the petals keep clear), `hollow`,
  `scrims` (explicit, 480 space). Animates only while something moves (zero frames at rest),
  pauses when hidden or off screen; under reduced motion it never turns, breathes or swells.
- `BloomMark` (`size`, `fill`, `title`): the static flower (header mark, empty states, 404).
- `SideArc` (`side`, `value`, `min`, `max`, `setpoint`, `state` ok | idle | error, `moving`,
  `dashed`, `radius`, `label`): a v3 arc as its own SVG; `SideArcShape` is the drawing, for custom
  SVGs; the geometry lives in `arcGeometry.js`. `setpoint` (round 7): the target as an 18 px
  hairline tick across the arc, no label; it is drawn over the fill, which climbs to it, meets it
  at the target and runs past it above. Home passes a scale fixed per mode on the left, the same
  as the panel (`pages/Home/boilerArc.js`: steam and the hot-boiler fault 20 to 170 °C, everything
  else 20 to 140 °C). Right (round 9): on Home, during a shot and on Done, the cup weight on 0 to
  1.25 x the target yield with a tick at the target, honey below it, cream from it, `dashed` (5 5)
  when estimated without a scale (`pages/Home/weightArc.js`); pressure is not on the rim. Without
  `max` the right arc is the pump (0 to 12 bar, fading in from 0.3 bar), as on the setup test.
- `Instrument`: a small Stage with arcs around free content (setup test step); `leftValue` /
  `rightValue` are ignored in v3.

## Charts

`RecorderChart` and `RecorderLegend` (import from `./RecorderChart.jsx` inside lazy pages, never
through the barrel). New props: `window` ([t0, t1] s, the sage bar), `targetWeight` (g, dashed
honey). Series: pressure cream, weight honey, flow cream 45 %, temperature latte dashed, previous
shot dashed. `applyChartTheme(Chart)` sets the Chart.js defaults (latte 13 px axes, deep tooltips).

## Shell

`shell/AppShell.jsx`: header with the BloomMark and "AnitaMate", the four section words centred
(from 600 px), the status row of glyphs (`HeaderStatus`: link, scale, tank, update); under 600 px
the words sit in a bottom band. `pageWidthOf(path)` picks the column. `ShotsNav` centres History /
Analyzer / Statistics under the header.
