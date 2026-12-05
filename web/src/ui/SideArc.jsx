import { useLingui } from '@lingui/react/macro';
import { COLORS } from './tokens.js';

// Geometry of spec section 3. Angles in degrees, 0 = 3 o'clock, growing clockwise (y down).
// Left arc (temperature) runs 130 -> 230 deg, right arc (pressure) 50 -> -50 deg; both rise
// from the bottom. Only the radius and the stroke scale change between panel, desktop and phone.
const SIDES = {
  left: { a0: 130, a1: 230, min: 0, max: 160, majors: 5, tone: COLORS.caramel },
  right: { a0: 50, a1: -50, min: 0, max: 12, majors: 5, tone: COLORS.roast },
};

const SIN50 = Math.sin((50 * Math.PI) / 180);
const COS50 = Math.cos((50 * Math.PI) / 180);
const FAULT_DASHES = 7;

const rad = a => (a * Math.PI) / 180;
const fmt = n => Math.round(n * 100) / 100;

function point(r, a) {
  return [r * Math.cos(rad(a)), r * Math.sin(rad(a))];
}

function angleOf(side, value, min, max) {
  const f = Math.max(0, Math.min(1, (value - min) / (max - min || 1)));
  return side.a0 + f * (side.a1 - side.a0);
}

// SVG arc between two angles, always drawn clockwise from the smaller angle.
function arcPath(r, from, to) {
  const a0 = Math.min(from, to);
  const a1 = Math.max(from, to);
  if (a1 - a0 < 0.05) return null;
  const [x0, y0] = point(r, a0);
  const [x1, y1] = point(r, a1);
  return `M${fmt(x0)} ${fmt(y0)} A${r} ${r} 0 ${a1 - a0 > 180 ? 1 : 0} 1 ${fmt(x1)} ${fmt(y1)}`;
}

function radial(r1, r2, a) {
  const [x1, y1] = point(r1, a);
  const [x2, y2] = point(r2, a);
  return { x1: fmt(x1), y1: fmt(y1), x2: fmt(x2), y2: fmt(y2) };
}

/** Stroke scale used by the spec: 1.25 on the desktop instrument (R 300), 1.0 below. */
export const arcScaleFor = radius => (radius >= 240 ? 1.25 : 1);

/**
 * Bounding box of one side arc relative to the arc centre (the instrument centre), in px.
 * Covers the setpoint index at any angle and the graduations at the ends.
 */
export function sideArcBox(radius, k = arcScaleFor(radius)) {
  const outer = radius + 12 * k; // index reaches R + 10k, plus its round cap
  const inner = (radius - 17 * k) * COS50 - 2 * k; // graduations at the arc ends
  const half = outer * SIN50 + 2 * k;
  return { outer, inner, half, width: outer - inner, height: 2 * half };
}

/** Top end of an arc relative to the centre: where the arc-end value sits. */
export function sideArcTop(radius, side = 'left') {
  const s = SIDES[side];
  const [x, y] = point(radius, s.a1);
  return { x, y };
}

/**
 * One manometer side scale (spec section 3): five printed graduations, a 2 px track, a value arc
 * rising from the bottom and the rust setpoint index crossing it. Rendered as its own SVG sized to
 * the arc's bounding box; the arc centre lies outside the box, `radius` px towards the middle.
 *
 * @param {object} props
 * @param {'left'|'right'} [props.side='left'] left = boiler temperature, right = pump pressure
 * @param {number|null} [props.value] current reading; no value arc when null or <= min
 * @param {number|null} [props.setpoint] rust index; omitted when null
 * @param {number} [props.min] defaults: 0 (both sides)
 * @param {number} [props.max] defaults: 160 (left, degC), 12 (right, bar)
 * @param {'ok'|'idle'|'error'} [props.state='ok'] idle = graduations + track; error = rust dashes
 * @param {number} [props.radius=166] centreline radius in px (desktop 300, phone 166, wizard 140)
 * @param {number} [props.k] stroke scale; defaults to 1.25 at R >= 240, else 1
 * @param {string} [props.tone] value colour; defaults to caramel (left) / roast (right)
 * @param {string} [props.label] accessible label; a translated default is built from the values
 * @param {string} [props.className]
 * @param {object} [props.style]
 */
export function SideArc({
  side = 'left',
  value = null,
  setpoint = null,
  min,
  max,
  state = 'ok',
  radius = 166,
  k,
  tone,
  label,
  className = '',
  style,
}) {
  const { t } = useLingui();
  const s = SIDES[side] ?? SIDES.left;
  const lo = min ?? s.min;
  const hi = max ?? s.max;
  const scale = k ?? arcScaleFor(radius);
  const box = sideArcBox(radius, scale);
  const R = radius;

  // viewBox in arc-centre coordinates: left arcs live at negative x, right arcs at positive x.
  const vx = side === 'left' ? -box.outer : box.inner;
  const viewBox = `${fmt(vx)} ${fmt(-box.half)} ${fmt(box.width)} ${fmt(box.height)}`;

  const parts = [];
  for (let i = 0; i < s.majors; i++) {
    const a = s.a0 + (i / (s.majors - 1)) * (s.a1 - s.a0);
    parts.push(
      <line
        key={`g${i}`}
        {...radial(R - 17 * scale, R - 9 * scale, a)}
        stroke={COLORS.scale}
        stroke-width={2 * scale}
        stroke-linecap='round'
      />,
    );
  }

  if (state === 'error') {
    const span = s.a1 - s.a0;
    const step = span / (2 * FAULT_DASHES - 1);
    for (let i = 0; i < FAULT_DASHES; i++) {
      const from = s.a0 + 2 * i * step;
      parts.push(
        <path
          key={`f${i}`}
          d={arcPath(R, from, from + step)}
          stroke={COLORS.rust}
          stroke-width={3 * scale}
          stroke-linecap='butt'
          fill='none'
        />,
      );
    }
  } else {
    parts.push(
      <path
        key='track'
        d={arcPath(R, s.a0, s.a1)}
        stroke={COLORS.grad}
        stroke-width={2 * scale}
        stroke-linecap='round'
        fill='none'
      />,
    );
    const hasValue = state === 'ok' && Number.isFinite(value) && value > lo;
    if (hasValue) {
      const d = arcPath(R, s.a0, angleOf(s, value, lo, hi));
      if (d)
        parts.push(
          <path
            key='value'
            d={d}
            stroke={tone ?? s.tone}
            stroke-width={4 * scale}
            stroke-linecap='round'
            fill='none'
          />,
        );
    }
    if (state === 'ok' && Number.isFinite(setpoint)) {
      parts.push(
        <line
          key='index'
          {...radial(R - 12 * scale, R + 10 * scale, angleOf(s, setpoint, lo, hi))}
          stroke={COLORS.rust}
          stroke-width={4 * scale}
          stroke-linecap='round'
        />,
      );
    }
  }

  const round = n => (Number.isFinite(n) ? Math.round(n * 10) / 10 : null);
  const v = round(value);
  const sp = round(setpoint);
  let aria = label;
  if (!aria) {
    if (state === 'error')
      aria = side === 'left' ? t`Boiler temperature sensor fault` : t`Pressure sensor fault`;
    else if (side === 'left')
      aria =
        v === null
          ? t`Boiler temperature`
          : sp === null
            ? t`Boiler ${v} degrees`
            : t`Boiler ${v} degrees, target ${sp}`;
    else
      aria =
        v === null
          ? t`Pump pressure`
          : sp === null
            ? t`Pump ${v} bar`
            : t`Pump ${v} bar, target ${sp}`;
  }

  return (
    <svg
      viewBox={viewBox}
      width={fmt(box.width)}
      height={fmt(box.height)}
      role='img'
      aria-label={aria}
      className={`am-side-arc ${className}`}
      style={style}
    >
      {parts}
    </svg>
  );
}
