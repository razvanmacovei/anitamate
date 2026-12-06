import { useLingui } from '@lingui/react/macro';

// v3 side arcs (plan 3, spec v3): the value, no graduations, no labels; 2 px, round caps. Round 7:
// the left arc also carries the target, a short hairline tick across it. Angles in degrees,
// 0 = 3 o'clock, growing clockwise (y down). Left (boiler) 130 -> 230 deg = 20 to 160 degC by
// default (the Machine page passes a scale per mode), rising from the bottom; right (pump)
// 50 -> -50 deg = 0 to 12 bar. On the Stage the arcs sit at r 228 of the 480 design space.
const SIDES = {
  left: { a0: 130, a1: 230, min: 20, max: 160 },
  right: { a0: 50, a1: -50, min: 0, max: 12 },
};

// Half length of the setpoint tick, across the arc, in px of the arc's own space.
const TICK = 9;

const SIN50 = Math.sin((50 * Math.PI) / 180);
const COS50 = Math.cos((50 * Math.PI) / 180);
const rad = a => (a * Math.PI) / 180;
const fmt = n => Math.round(n * 100) / 100;

function point(r, a, cx = 0, cy = 0) {
  return [cx + r * Math.cos(rad(a)), cy + r * Math.sin(rad(a))];
}

function angleOf(side, value, min, max) {
  const f = Math.max(0, Math.min(1, (value - min) / (max - min || 1)));
  return side.a0 + f * (side.a1 - side.a0);
}

// SVG arc between two angles, always drawn clockwise from the smaller angle.
function arcPath(r, from, to, cx = 0, cy = 0) {
  const a0 = Math.min(from, to);
  const a1 = Math.max(from, to);
  if (a1 - a0 < 0.05) return null;
  const [x0, y0] = point(r, a0, cx, cy);
  const [x1, y1] = point(r, a1, cx, cy);
  return `M${fmt(x0)} ${fmt(y0)} A${r} ${r} 0 ${a1 - a0 > 180 ? 1 : 0} 1 ${fmt(x1)} ${fmt(y1)}`;
}

/** Kept for old call sites: v3 arcs have one stroke width everywhere. */
export const arcScaleFor = () => 1;

/** Bounding box of one side arc relative to the arc centre, in px. */
export function sideArcBox(radius) {
  const outer = radius + 2;
  const inner = radius * COS50 - 2;
  const half = radius * SIN50 + 2;
  return { outer, inner, half, width: outer - inner, height: 2 * half };
}

/** Top end of an arc relative to the centre. */
export function sideArcTop(radius, side = 'left') {
  const s = SIDES[side] ?? SIDES.left;
  const [x, y] = point(radius, s.a1);
  return { x, y };
}

/**
 * The arc's drawing as SVG elements around the centre (cx, cy): used by SideArc and by the Stage,
 * which draws both arcs in one 480 x 480 SVG. Returns null when there is nothing to draw.
 */
export function SideArcShape({
  side = 'left',
  value = null,
  min,
  max,
  setpoint = null,
  state = 'ok',
  moving = false,
  radius = 228,
  cx = 0,
  cy = 0,
  tone,
}) {
  const s = SIDES[side] ?? SIDES.left;
  const lo = min ?? s.min;
  const hi = max ?? s.max;
  if (state === 'error') {
    if (side !== 'left') return null;
    return (
      <path
        d={arcPath(radius, s.a0, s.a1, cx, cy)}
        className='am-arc am-arc--fault'
        fill='none'
        stroke-dasharray='3 9'
        stroke-linecap='butt'
      />
    );
  }
  if (state !== 'ok') return null;
  const tick = side === 'left' && Number.isFinite(setpoint) && setpoint > 0 ? setpoint : null;
  const d =
    Number.isFinite(value) && value > lo
      ? arcPath(radius, s.a0, angleOf(s, value, lo, hi), cx, cy)
      : null;
  // The pump arc appears with the pressure: hidden at 0, full from 0.8 bar.
  const opacity = side === 'right' ? Math.max(0, Math.min(1, (value - 0.3) / 0.5)) : 1;
  const fill = d && opacity > 0 && (
    <path
      d={d}
      className={`am-arc ${moving && side === 'left' ? 'am-arc--moving' : ''}`}
      style={{ opacity: opacity < 1 ? opacity : undefined, stroke: tone }}
      fill='none'
      stroke-linecap='round'
    />
  );
  if (tick === null) return fill || null;
  // The target: a short line across the arc, drawn over the fill (as on the panel) so it stays
  // readable when the fill reaches it or runs past it.
  const a = angleOf(s, tick, lo, hi);
  const [x0, y0] = point(radius - TICK, a, cx, cy);
  const [x1, y1] = point(radius + TICK, a, cx, cy);
  return (
    <>
      {fill}
      <line
        x1={fmt(x0)}
        y1={fmt(y0)}
        x2={fmt(x1)}
        y2={fmt(y1)}
        className='am-arc-tick'
        stroke-linecap='round'
      />
    </>
  );
}

function useArcLabel(side, value, state, label, setpoint = null) {
  const { t } = useLingui();
  if (label) return label;
  const v = Number.isFinite(value) ? Math.round(value * 10) / 10 : null;
  const target = Number.isFinite(setpoint) && setpoint > 0 ? Math.round(setpoint) : null;
  if (state === 'error')
    return side === 'left' ? t`Boiler temperature sensor fault` : t`Pressure sensor fault`;
  if (side === 'left' && v !== null && target !== null)
    return t`Boiler ${v} degrees, target ${target} degrees`;
  if (side === 'left') return v === null ? t`Boiler temperature` : t`Boiler ${v} degrees`;
  return v === null ? t`Pump pressure` : t`Pump ${v} bar`;
}

/**
 * One v3 side arc as its own SVG, sized to the arc's bounding box (the arc centre lies outside the
 * box, `radius` px towards the middle). The Stage draws its arcs itself; use this one elsewhere.
 * The value is never animated: it follows the data.
 *
 * @param {object} props
 * @param {'left'|'right'} [props.side='left'] left = boiler temperature, right = pump pressure
 * @param {number|null} [props.value] current reading; nothing drawn when null or at the minimum
 * @param {number} [props.min] defaults: 20 (left, degC), 0 (right, bar)
 * @param {number} [props.max] defaults: 160 (left), 12 (right)
 * @param {number|null} [props.setpoint] left only: the target, an 18 px hairline tick across the
 *   arc (round 7); the fill climbs to it, meets it at the target and runs past it above
 * @param {'ok'|'idle'|'error'} [props.state='ok'] idle = nothing; error = honey dashes (left)
 * @param {boolean} [props.moving] the boiler is travelling (more than 1.5 deg from its target, or
 *   above 150 degC): the left arc is honey, and melts back to cream over 900 ms on arrival
 * @param {number} [props.radius=166] centreline radius in px
 * @param {string} [props.tone] explicit stroke colour
 * @param {string} [props.label] accessible label; a translated default is built from the value
 * @param {string} [props.className]
 * @param {object} [props.style]
 */
export function SideArc({
  side = 'left',
  value = null,
  min,
  max,
  setpoint = null,
  state = 'ok',
  moving = false,
  radius = 166,
  tone,
  label,
  className = '',
  style,
}) {
  const aria = useArcLabel(side, value, state, label, setpoint);
  const box = sideArcBox(radius);
  const vx = side === 'left' ? -box.outer : box.inner;
  const viewBox = `${fmt(vx)} ${fmt(-box.half)} ${fmt(box.width)} ${fmt(box.height)}`;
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
      <SideArcShape
        side={side}
        value={value}
        min={min}
        max={max}
        setpoint={setpoint}
        state={state}
        moving={moving}
        radius={radius}
        tone={tone}
      />
    </svg>
  );
}

export { useArcLabel };
