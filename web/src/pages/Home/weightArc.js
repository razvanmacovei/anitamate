// The right arc during a shot and on Done (round 9): the cup weight, filling from the bottom up
// on a scale fixed per shot (0 to 1.25 x the target yield), with a tick at the target. Pressure
// is not on the rim any more (the live chart and the last shot keep it). No lingui and no JSX
// here, so the node tests can import it.

/** The scale's top, as a multiple of the target yield: the tick sits at 80 % of the arc. */
export const WEIGHT_HEADROOM = 1.25;

// Grams under the target that already count as reached (prototype: w >= yield - 0.05).
const REACHED_EPS = 0.05;

const num = v => (typeof v === 'number' && Number.isFinite(v) ? v : null);

/**
 * The right arc's props for the Stage: { min, max, value, setpoint, moving, dashed }, or null
 * without a target yield. `moving` (honey) while the weight is below the target, cream at or past
 * it. `dashed` when the weight is estimated from the flow (no scale). `value` is null when there
 * is no weight at all: the tick alone.
 *
 * @param {object} p
 * @param {number} p.target the target yield in grams; 0 or missing means none
 * @param {boolean} p.scale a scale is connected (the weight is measured)
 * @param {number} [p.weight] the scale's reading in grams
 * @param {number} [p.volume] the estimated coffee volume (no scale), in grams
 */
export function weightArc({ target, scale, weight, volume }) {
  const t = num(target);
  if (t === null || t <= 0) return null;
  let value = null;
  let dashed = false;
  if (scale) value = Math.max(0, num(weight) ?? 0);
  else if (num(volume) !== null && volume > 0) {
    value = volume;
    dashed = true;
  }
  return {
    min: 0,
    max: t * WEIGHT_HEADROOM,
    value,
    setpoint: t,
    moving: value !== null && value < t - REACHED_EPS,
    dashed,
  };
}
