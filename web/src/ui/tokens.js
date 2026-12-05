// JS mirror of src/ui/tokens.css for code that cannot use CSS variables (Chart.js canvas, the
// Bloom, computed SVG geometry). Keep the values identical to the --am-* properties.

const CREAM_RGB = '246,232,216';
const cream = a => `rgba(${CREAM_RGB},${a})`;

export const COLORS = Object.freeze({
  copper: '#8C4A2C',
  ground: '#84432A',
  rim: '#6A3018',
  deep: '#5A2813',
  cream: '#F6E8D8',
  latte: '#F0DCC8',
  honey: '#F8D38A',
  sage: '#CDE3B2',
  coral: '#FFC3B0',
  glass: cream(0.14),
  glassSoft: cream(0.05),
  hair: cream(0.22),
  line: cream(0.35),
  faint: cream(0.6),
  travel: cream(0.72),
});

// Opaque equivalents of the translucent recipes over the ground (for canvas fills that must not
// stack, e.g. a tooltip background drawn twice).
export const OPAQUE = Object.freeze({
  glass: '#945A42',
  glassSoft: '#8A4B33',
  hair: '#9D6750',
  line: '#AC7D67',
  faint: '#C8A692',
  travel: '#D6BAA7',
});

// One meaning per colour on every chart (the prototype's chart()).
export const SERIES = Object.freeze({
  pressure: COLORS.cream, // 2 px solid
  weight: COLORS.honey, // 2 px solid
  flow: cream(0.45), // 1.4 px solid
  temperature: 'rgba(240,220,200,0.7)', // latte 70%, 1.2 px, dash [3, 5]
  ghost: cream(0.25), // previous shot, dash [4, 6]
  target: 'rgba(248,211,138,0.5)', // target weight line, dash [2, 6]
  window: COLORS.sage, // the time window bar on the baseline, 2.5 px
});

// How each series is stroked (width in px, dash pattern).
export const SERIES_STROKE = Object.freeze({
  pressure: { width: 2, dash: [] },
  weight: { width: 2, dash: [] },
  flow: { width: 1.4, dash: [] },
  temperature: { width: 1.2, dash: [3, 5] },
  ghost: { width: 1.5, dash: [4, 6] },
  target: { width: 1.5, dash: [2, 6] },
  window: { width: 2.5, dash: [] },
});

// Stroke widths in px (plan 2.7). Nothing thicker than 2 except the chart window bar.
export const STROKES = Object.freeze({
  hairline: 1,
  line: 1.5,
  arc: 2,
  glyph: 1.6,
  glyphStatus: 1.5,
  glyphOnSolid: 2,
  glyphOnGlass: 1.8,
  trace: 2,
  baseline: 1.5,
});

export const FONTS = Object.freeze({
  display: "'Fraunces Soft', Georgia, serif",
  sans: "'Nunito', system-ui, sans-serif",
});

// Top of a line-height 1 box to the baseline, in em (hhea metrics).
export const BASELINE = Object.freeze({ display: 0.8615, sans: 0.829 });

// Durations in ms (plan 2.8). Prefer the CSS variables in stylesheets.
export const MOTION = Object.freeze({
  press: 160,
  route: 140,
  hover: 150,
  popover: 180,
  modalIn: 200,
  modalOut: 140,
  index: 220,
  sheetIn: 320,
  sheetOut: 220,
  wordOut: 120,
  wordIn: 200,
  ready: 600,
  slide: 260,
  easeOut: 'cubic-bezier(0.23, 1, 0.32, 1)',
  easeInOut: 'cubic-bezier(0.77, 0, 0.175, 1)',
  easeDrawer: 'cubic-bezier(0.32, 0.72, 0, 1)',
});

// The web's ready band (plan 8): Start is offered within this many degrees of the target.
export const READY_BAND = 1.5;

export { BLOOM } from './bloom/bloom.js';

export function prefersReducedMotion() {
  return (
    typeof window !== 'undefined' &&
    !!window.matchMedia?.('(prefers-reduced-motion: reduce)').matches
  );
}
