// Line-art glyphs from the "Manometer" mockups (docs/design/final/html/build.py), centred on the
// origin. 2 px strokes, round caps and joins; small status glyphs use 1.7 to 1.8 px.
// No icon font: these few paths are smaller than one FontAwesome import.

const P = (d, w) => ({ d, w });

// Knock-out fill for the hollow knobs of the adjust glyph: the background behind the glyph.
const KNOCKOUT = 'var(--am-glyph-knockout, var(--am-paper))';

const GLYPHS = {
  play: [P('M-5 -10 L12 0 L-5 10 Z')], // shifted 2 px right for optical centring
  stop: [{ rect: { x: -9, y: -9, width: 18, height: 18, rx: 2.5 } }],
  check: [P('M-10 1 L-3 8 L11 -8')],
  plus: [P('M-8 0 H8 M0 -8 V8')],
  minus: [P('M-8 0 H8')],
  close: [P('M-7 -7 L7 7 M7 -7 L-7 7')],
  power: [P('M-6.5 -5.5 A9 9 0 1 0 6.5 -5.5 M0 -11 V-2', 1.8)],
  restart: [P('M9 -4 A10 10 0 1 0 10 3 M10 -12 V-4 H2')],
  steam: [
    P('M-8 11 c-4 -4 4 -7 0 -11 c-4 -4 4 -7 0 -11'),
    P('M0 11 c-4 -4 4 -7 0 -11 c-4 -4 4 -7 0 -11'),
    P('M8 11 c-4 -4 4 -7 0 -11 c-4 -4 4 -7 0 -11'),
  ],
  // Group head: a bar with two rows of falling drops.
  flush: [P('M-11 -9 H11 M-6 -3 V0 M0 -3 V0 M6 -3 V0 M-6 5 V8 M0 5 V8 M6 5 V8')],
  adjust: [
    P('M-11 -5 H11 M-11 5 H11', 1.8),
    { circle: { cx: -4, cy: -5, r: 3.2 }, w: 1.8, knockout: true },
    { circle: { cx: 5, cy: 5, r: 3.2 }, w: 1.8, knockout: true },
  ],
  next: [P('M-3 -9 L5 0 L-3 9')],
  back: [P('M3 -9 L-5 0 L3 9')],
  save: [P('M0 -10 V4 M-6 -2 L0 4 L6 -2 M-10 10 H10')],
  saveNew: [P('M-9 -4 H3 M-3 -10 V2 M-10 10 H10 M6 -10 V4')],
  chevronDown: [P('M-5 -2.5 L0 2.5 L5 -2.5', 1.8)],
  wifi: [
    P('M-9 -3 A13 13 0 0 1 9 -3 M-5.5 1 A8 8 0 0 1 5.5 1', 1.7),
    { dot: { cx: 0, cy: 5, r: 1.7 } },
  ],
  scale: [P('M-10 6 H10 M-7 6 L-5 -3 H5 L7 6 M-3 -6 H3', 1.7)],
  cup: [P('M-9 -6 H7 V2 A6 6 0 0 1 1 8 H-3 A6 6 0 0 1 -9 2 Z M7 -3 A3.5 3.5 0 0 1 7 4', 1.8)],
  update: [P('M0 -9 V3 M-5 -2 L0 3 L5 -2 M-8 8 H8', 1.7)],
  water: [P('M0 -10 C-6 -2 -8 2 -8 4 A8 8 0 0 0 8 4 C8 2 6 -2 0 -10 Z', 1.8)],
  // The fault mark: a ring with "!". Drawn in a 32 px box.
  bang: [
    { circle: { cx: 0, cy: 0, r: 15 }, w: 2 },
    P('M0 -8 V1', 2.2),
    { dot: { cx: 0, cy: 7, r: 1.7 } },
  ],
  // Small "!" without the ring, for inline notices.
  alert: [P('M0 -8 V2', 2.2), { dot: { cx: 0, cy: 8, r: 1.7 } }],
};

const BOX = { bang: 16 };

export const GLYPH_NAMES = Object.keys(GLYPHS);

/**
 * @param {object} props
 * @param {keyof typeof GLYPHS} props.name
 * @param {number} [props.size=24] rendered box in px (the glyph art is drawn for 24)
 * @param {number} [props.strokeWidth] override every stroke width
 * @param {string} [props.title] accessible name; omit for decorative glyphs
 * @param {string} [props.className]
 * @param {object} [props.style]
 */
export function Glyph({ name, size = 24, strokeWidth, title, className = '', style }) {
  const parts = GLYPHS[name];
  if (!parts) return null;
  const b = BOX[name] ?? 12;
  const width = strokeWidth;
  return (
    <svg
      viewBox={`${-b} ${-b} ${2 * b} ${2 * b}`}
      width={size}
      height={size}
      className={`am-glyph ${className}`}
      style={style}
      role={title ? 'img' : undefined}
      aria-label={title || undefined}
      aria-hidden={title ? undefined : 'true'}
      focusable='false'
      fill='none'
      stroke='currentColor'
      stroke-linecap='round'
      stroke-linejoin='round'
    >
      {parts.map((p, i) => {
        if (p.d) return <path key={i} d={p.d} stroke-width={width ?? p.w ?? 2} />;
        if (p.rect) return <rect key={i} {...p.rect} stroke-width={width ?? 2} />;
        if (p.dot) return <circle key={i} {...p.dot} fill='currentColor' stroke='none' />;
        if (p.circle)
          return (
            <circle
              key={i}
              {...p.circle}
              fill={p.knockout ? KNOCKOUT : 'none'}
              stroke-width={width ?? p.w ?? 2}
            />
          );
        return null;
      })}
    </svg>
  );
}
