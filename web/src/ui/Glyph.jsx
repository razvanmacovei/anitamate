// The v3 hairline glyph set: the prototype's IC table (docs/design/v2/prototype/index.html), drawn
// on a 24 grid with round caps and joins. The stroke is given in screen px and stays that width at
// any size (1.6 by default; status glyphs 1.5, on a solid disc 2). No icon font.
//
// Every entry is a list of [tag, attributes] drawn inside a <g stroke="currentColor" fill="none">;
// filled parts carry fill="currentColor" themselves.

const IC = {
  wifi: [
    ['path', { d: 'M2.6 9.4a13.6 13.6 0 0 1 18.8 0' }],
    ['path', { d: 'M5.8 12.7a9 9 0 0 1 12.4 0' }],
    ['path', { d: 'M9 15.9a4.4 4.4 0 0 1 6 0' }],
    ['circle', { cx: '12', cy: '19.3', r: '1.2', fill: 'currentColor', stroke: 'none' }],
  ],
  bt: [['path', { d: 'M6.5 7.5l10 9-4.5 4V3.5l4.5 4-10 9' }]],
  slash: [['path', { d: 'M3.5 3.5l17 17' }]],
  cupTop: [
    ['circle', { cx: '11', cy: '12', r: '7.6' }],
    ['circle', { cx: '11', cy: '12', r: '4.2' }],
    ['path', { d: 'M18.6 10.6h1.3a1.4 1.4 0 0 1 0 2.8h-1.3' }],
  ],
  jug: [
    [
      'path',
      {
        d: 'M5.6 8.6h10.6l-1.2 3 1.4 7.6a1.4 1.4 0 0 1-1.4 1.7H8.2a1.4 1.4 0 0 1-1.4-1.7l1.5-7.6z',
      },
    ],
    ['path', { d: 'M16.2 12.6h.9a2 2 0 0 1 2 2v1.6a2 2 0 0 1-2 2h-.6' }],
    ['path', { d: 'M10.2 2.6c-1 1.2 1 1.9 0 3.4M13.6 2.6c-1 1.2 1 1.9 0 3.4' }],
  ],
  water: [
    [
      'path',
      { d: 'M12 3.2c3.4 4.3 5.8 7.4 5.8 10.6a5.8 5.8 0 0 1-11.6 0c0-3.2 2.4-6.3 5.8-10.6z' },
    ],
  ],
  flush: [
    ['path', { d: 'M7.5 4.5h9A1.5 1.5 0 0 1 18 6v1.5H6V6a1.5 1.5 0 0 1 1.5-1.5z' }],
    ['path', { d: 'M8.2 11v2.2M12 11v3.4M15.8 11v2.2M8.2 17v1.4M12 18.6v1.4M15.8 17v1.4' }],
  ],
  grind: [
    ['path', { d: 'M5.5 3.5h13l-3.6 6.5H9.1z' }],
    ['rect', { x: '8', y: '10', width: '8', height: '7', rx: '1.2' }],
    ['path', { d: 'M10.5 17v3.5h3V17' }],
  ],
  moon: [['path', { d: 'M15.2 3.9a8.6 8.6 0 1 0 4.9 13.4 7.2 7.2 0 0 1-4.9-13.4z' }]],
  info: [
    ['circle', { cx: '12', cy: '12', r: '9' }],
    ['path', { d: 'M12 11v5.5' }],
    ['circle', { cx: '12', cy: '7.7', r: '1', fill: 'currentColor', stroke: 'none' }],
  ],
  power: [
    ['path', { d: 'M12 3.5v8' }],
    ['path', { d: 'M7.2 6.6a7.5 7.5 0 1 0 9.6 0' }],
  ],
  chevL: [['path', { d: 'M15 4.5L7.5 12l7.5 7.5' }]],
  chevR: [['path', { d: 'M8.25 4.5l7.5 7.5-7.5 7.5' }]],
  chevD: [['path', { d: 'M7 9.5l5 5 5-5' }]],
  minus: [['path', { d: 'M5.5 12h13' }]],
  plus: [['path', { d: 'M5.5 12h13M12 5.5v13' }]],
  check: [['path', { d: 'M5 12.5l4.5 4.5L19 7.5' }]],
  alert: [
    ['circle', { cx: '12', cy: '12', r: '9' }],
    ['path', { d: 'M12 7.2v6' }],
    ['circle', { cx: '12', cy: '16.6', r: '1', fill: 'currentColor', stroke: 'none' }],
  ],
  // round 6: the triangle placed by eye in the disc (box 1 px right of centre, centroid 1 px left)
  play: [
    [
      'path',
      {
        d: 'M7.8 5.8v12.4L18 12z',
        fill: 'currentColor',
        'stroke-width': '2.2',
        'stroke-linejoin': 'round',
      },
    ],
  ],
  stop: [
    [
      'rect',
      {
        x: '6.6',
        y: '6.6',
        width: '10.8',
        height: '10.8',
        rx: '2.2',
        fill: 'currentColor',
        stroke: 'none',
      },
    ],
  ],
  stopLine: [['rect', { x: '7', y: '7', width: '10', height: '10', rx: '1.6' }]],
  restart: [
    ['path', { d: 'M19.4 12.6a7.5 7.5 0 1 1-2.3-6' }],
    ['path', { d: 'M17.6 3.4v3.4h-3.4' }],
  ],
  up: [['path', { d: 'M12 19.5V5M6.5 10.5L12 5l5.5 5.5' }]],
  down: [['path', { d: 'M12 4.5V19M6.5 13.5L12 19l5.5-5.5' }]],
  close: [['path', { d: 'M6.5 6.5l11 11M17.5 6.5l-11 11' }]],
  update: [
    ['path', { d: 'M12 4v10.5M7.6 10.2L12 14.6l4.4-4.4' }],
    ['path', { d: 'M5.5 19.5h13' }],
  ],
  // Web additions in the same hand.
  search: [
    ['circle', { cx: '10.5', cy: '10.5', r: '6.5' }],
    ['path', { d: 'M15.4 15.4L20 20' }],
  ],
  lock: [
    ['rect', { x: '5.5', y: '10.5', width: '13', height: '10', rx: '2' }],
    ['path', { d: 'M8.5 10.5V8a3.5 3.5 0 0 1 7 0v2.5' }],
  ],
  more: [
    ['circle', { cx: '5.5', cy: '12', r: '1.3', fill: 'currentColor', stroke: 'none' }],
    ['circle', { cx: '12', cy: '12', r: '1.3', fill: 'currentColor', stroke: 'none' }],
    ['circle', { cx: '18.5', cy: '12', r: '1.3', fill: 'currentColor', stroke: 'none' }],
  ],
  star: [['path', { d: 'M12 3.8l2.5 5.2 5.7.8-4.1 4 1 5.6-5.1-2.7-5.1 2.7 1-5.6-4.1-4 5.7-.8z' }]],
  starFilled: [
    [
      'path',
      {
        d: 'M12 3.8l2.5 5.2 5.7.8-4.1 4 1 5.6-5.1-2.7-5.1 2.7 1-5.6-4.1-4 5.7-.8z',
        fill: 'currentColor',
      },
    ],
  ],
  scale: [['path', { d: 'M3.5 18h17M6.5 18l2-9h7l2 9M9.5 6h5' }]],
  adjust: [
    ['path', { d: 'M4 8h16M4 16h16' }],
    ['circle', { cx: '9', cy: '8', r: '2.4', fill: 'var(--am-glyph-knockout, var(--am-ground))' }],
    [
      'circle',
      { cx: '15', cy: '16', r: '2.4', fill: 'var(--am-glyph-knockout, var(--am-ground))' },
    ],
  ],
  save: [
    ['path', { d: 'M12 4v10.5M7.6 10.2L12 14.6l4.4-4.4' }],
    ['path', { d: 'M5.5 19.5h13' }],
  ],
  saveNew: [['path', { d: 'M4 9h9M8.5 4.5v9M4 19.5h16M17 4v10' }]],
  drag: [['path', { d: 'M5 9h14M5 15h14' }]],
  trash: [['path', { d: 'M4.5 7h15M9.5 7V4.5h5V7M6.5 7l1 12.5h9l1-12.5' }]],
  edit: [
    [
      'path',
      { d: 'M4.5 19.5l1-4.5L15.8 4.7a1.9 1.9 0 0 1 2.7 0l.8.8a1.9 1.9 0 0 1 0 2.7L9 18.5z' },
    ],
  ],
  link: [
    ['path', { d: 'M10 14a4 4 0 0 0 5.7 0l3-3a4 4 0 0 0-5.7-5.7l-1 1' }],
    ['path', { d: 'M14 10a4 4 0 0 0-5.7 0l-3 3a4 4 0 0 0 5.7 5.7l1-1' }],
  ],
  share: [
    ['path', { d: 'M12 15V3.5M7.6 7.9L12 3.5l4.4 4.4' }],
    ['path', { d: 'M5.5 12.5v7h13v-7' }],
  ],
};

// Names kept from the "Manometer" set so existing pages keep compiling.
const ALIASES = {
  next: 'chevR',
  back: 'chevL',
  steam: 'jug',
  cup: 'cupTop',
  bang: 'alert',
  chevronDown: 'chevD',
};

export const GLYPH_NAMES = [...Object.keys(IC), ...Object.keys(ALIASES)];

/**
 * One hairline glyph on the 24 grid.
 *
 * @param {object} props
 * @param {string} props.name a GLYPH_NAMES entry: wifi, bt, cupTop, jug, water, flush, grind,
 *   power, chevL, chevR, minus, plus, check, alert, play, stop, stopLine, up, down, ...
 * @param {number} [props.size=24] rendered box in px
 * @param {number} [props.strokeWidth=1.6] stroke in screen px, whatever the size
 * @param {boolean} [props.slashed] draws the slash over the glyph (not connected)
 * @param {string} [props.title] accessible name; omit for decorative glyphs
 * @param {string} [props.className]
 * @param {object} [props.style]
 */
export function Glyph({
  name,
  size = 24,
  strokeWidth = 1.6,
  slashed = false,
  title,
  className = '',
  style,
}) {
  const key = ALIASES[name] ?? name;
  const markup = IC[key];
  if (!markup) return null;
  const sw = Math.round(((strokeWidth * 24) / size) * 1000) / 1000;
  return (
    <svg
      viewBox='0 0 24 24'
      width={size}
      height={size}
      className={`am-glyph ${className}`}
      style={style}
      role={title ? 'img' : undefined}
      aria-label={title || undefined}
      aria-hidden={title ? undefined : 'true'}
      focusable='false'
    >
      <g
        fill='none'
        stroke='currentColor'
        stroke-width={sw}
        stroke-linecap='round'
        stroke-linejoin='round'
      >
        {(slashed ? [...markup, ...IC.slash] : markup).map(([Tag, attrs], i) => (
          <Tag key={i} {...attrs} />
        ))}
      </g>
    </svg>
  );
}
