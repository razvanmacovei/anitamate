// The side arcs' geometry, shared by SideArc and the node tests (no JSX, no lingui). Angles in
// degrees, 0 = 3 o'clock, growing clockwise (y down), as in SVG.

/**
 * Left (boiler) 130 -> 230 deg, rising from the bottom: 20 to 160 degC by default (the Stage passes
 * a scale per mode). Right 50 -> -50 deg, rising from the bottom: the pump, 0 to 12 bar, by default
 * (setup test); Home passes the cup weight's scale instead (round 9).
 */
export const SIDES = Object.freeze({
  left: Object.freeze({ a0: 130, a1: 230, min: 20, max: 160 }),
  right: Object.freeze({ a0: 50, a1: -50, min: 0, max: 12 }),
});

/** Half length of the target tick, across the arc: 18 px long (r 219 to 237 on the Stage). */
export const TICK = 9;

const rad = a => (a * Math.PI) / 180;

/** Rounds to 2 decimals for SVG attributes. */
export const fmt = n => Math.round(n * 100) / 100;

/** The point at radius r and angle a around (cx, cy). */
export function point(r, a, cx = 0, cy = 0) {
  return [cx + r * Math.cos(rad(a)), cy + r * Math.sin(rad(a))];
}

/** The angle of a value on a side's arc, clamped to its ends. */
export function angleOf(side, value, min, max) {
  const f = Math.max(0, Math.min(1, (value - min) / (max - min || 1)));
  return side.a0 + f * (side.a1 - side.a0);
}

/** SVG arc between two angles, always drawn clockwise from the smaller angle; null when tiny. */
export function arcPath(r, from, to, cx = 0, cy = 0) {
  const a0 = Math.min(from, to);
  const a1 = Math.max(from, to);
  if (a1 - a0 < 0.05) return null;
  const [x0, y0] = point(r, a0, cx, cy);
  const [x1, y1] = point(r, a1, cx, cy);
  return `M${fmt(x0)} ${fmt(y0)} A${r} ${r} 0 ${a1 - a0 > 180 ? 1 : 0} 1 ${fmt(x1)} ${fmt(y1)}`;
}

/** The target tick at angle a: a line across the arc, from r - TICK to r + TICK. */
export function tickLine(r, a, cx = 0, cy = 0) {
  const [x1, y1] = point(r - TICK, a, cx, cy);
  const [x2, y2] = point(r + TICK, a, cx, cy);
  return { x1: fmt(x1), y1: fmt(y1), x2: fmt(x2), y2: fmt(y2) };
}
