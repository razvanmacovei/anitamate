// JS mirror of src/ui/tokens.css for code that cannot use CSS variables (Chart.js canvas,
// computed SVG geometry). Keep the values identical to the --am-* properties.

export const COLORS = Object.freeze({
  paper: '#F7EFE6',
  porcelain: '#FBF8F2',
  well: '#EDE5D9',
  press: '#E6DBCE',
  ink: '#292019',
  roast: '#5A493A',
  haze: '#8C7D6B',
  grad: '#CEBEAD',
  scale: '#AD9A84',
  caramel: '#AD7942',
  rust: '#8C3D21',
  cream: '#F7E7D6',
  sage: '#6B7D63',
});

// Shot series colours (spec 5.1 / 5.8): one meaning per colour, everywhere.
export const SERIES = Object.freeze({
  pressure: COLORS.roast,
  weight: COLORS.ink,
  flow: COLORS.scale,
  temperature: COLORS.caramel,
  ghost: COLORS.grad, // previous shot, dashed
});

// Stroke widths in px at scale 1 (spec 2.3).
export const STROKES = Object.freeze({
  track: 2,
  value: 4,
  graduation: 2,
  index: 4,
  fault: 3,
  ringPrimary: 2,
  ringSecondary: 1.5,
  glyph: 2,
  baseline: 1.5,
  trace: 2,
});

export const FONTS = Object.freeze({
  display: "'Fraunces Soft', Georgia, serif",
  sans: "'Nunito', system-ui, sans-serif",
});

// Durations in ms (spec 2.5). Prefer the CSS variables in stylesheets.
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
  easeOut: 'cubic-bezier(0.23, 1, 0.32, 1)',
  easeInOut: 'cubic-bezier(0.77, 0, 0.175, 1)',
  easeDrawer: 'cubic-bezier(0.32, 0.72, 0, 1)',
});

export function prefersReducedMotion() {
  return (
    typeof window !== 'undefined' &&
    !!window.matchMedia?.('(prefers-reduced-motion: reduce)').matches
  );
}
