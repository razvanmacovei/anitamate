import { useLingui } from '@lingui/react/macro';

import { angleOf, arcPath, fmt, point, SIDES, tickLine } from './arcGeometry.js';

// v3 side arcs (plan 3, spec v3): the value, no graduations, no labels; 2 px, round caps. Round 7:
// the left arc carries the target, a short hairline tick across it. Round 9: on Home the right
// arc is the cup weight during a shot, with its own tick at the target yield; elsewhere (setup
// test) it is still the pump. Geometry in arcGeometry.js. On the Stage the arcs sit at r 228 of
// the 480 design space.

const SIN50 = Math.sin((50 * Math.PI) / 180);
const COS50 = Math.cos((50 * Math.PI) / 180);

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
  dashed = false,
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
  const tick = Number.isFinite(setpoint) && setpoint > 0 ? setpoint : null;
  const d =
    Number.isFinite(value) && value > lo
      ? arcPath(radius, s.a0, angleOf(s, value, lo, hi), cx, cy)
      : null;
  // The pump (right arc on its default scale) appears with the pressure: hidden at 0, full from
  // 0.8 bar. Any other quantity (the cup weight) is drawn as it is.
  const pump = side === 'right' && max == null;
  const opacity = pump ? Math.max(0, Math.min(1, (value - 0.3) / 0.5)) : 1;
  const fill = d && opacity > 0 && (
    <path
      d={d}
      className={`am-arc ${moving ? 'am-arc--moving' : ''}`}
      style={{ opacity: opacity < 1 ? opacity : undefined, stroke: tone }}
      fill='none'
      stroke-linecap={dashed ? 'butt' : 'round'}
      stroke-dasharray={dashed ? '5 5' : undefined}
    />
  );
  if (tick === null) return fill || null;
  // The target: a short line across the arc, drawn over the fill (as on the panel) so it stays
  // readable when the fill reaches it or runs past it.
  return (
    <>
      {fill}
      <line
        {...tickLine(radius, angleOf(s, tick, lo, hi), cx, cy)}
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
 *   on its default scale, or any other quantity with min and max (Home: the cup weight, round 9)
 * @param {number|null} [props.value] current reading; nothing drawn when null or at the minimum
 * @param {number} [props.min] defaults: 20 (left, degC), 0 (right, bar)
 * @param {number} [props.max] defaults: 160 (left), 12 (right; on this default scale the arc
 *   fades in from 0.3 bar)
 * @param {number|null} [props.setpoint] the target, an 18 px hairline tick across the arc (round
 *   7); the fill climbs to it, meets it at the target and runs past it above
 * @param {'ok'|'idle'|'error'} [props.state='ok'] idle = nothing; error = honey dashes (left)
 * @param {boolean} [props.moving] honey: the boiler is travelling (more than 1.5 deg from its
 *   target, or above 150 degC), or the cup is still below its target; melts back to cream over
 *   900 ms on arrival
 * @param {boolean} [props.dashed] 5 5 dashes: an estimated value (the weight without a scale)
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
  dashed = false,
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
        dashed={dashed}
        radius={radius}
        tone={tone}
      />
    </svg>
  );
}

export { useArcLabel };
