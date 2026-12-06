// The left (boiler) arc on every screen where the machine is on (round 7): a tick at the target
// and the fill from the bottom up to the reading, on a scale fixed per mode so the tick does not
// wander. No lingui and no JSX here, so the node tests can import it.
import { READY_BAND } from '../../ui/tokens.js';

/**
 * Fixed scales in degC, the same as the panel (prototype tmaxOf). Steam targets go up to 165
 * (machineProfileFields), so the steam scale ends at 170 (135 sits at 77 %); the hot-boiler fault
 * uses it too. Brew, water, grind and turning off end at 140 (93 sits at 61 %), which leaves room
 * above the tick for the boiler still hot from steam on the brew screen.
 */
export const ARC_SCALE = Object.freeze({
  steam: Object.freeze({ min: 20, max: 170 }),
  boiler: Object.freeze({ min: 20, max: 140 }),
});

const num = v => (typeof v === 'number' && Number.isFinite(v) ? v : null);

/** The scale of the left arc in a machine mode (0 standby, 1 brew, 2 steam, 3 water, 4 grind). */
export function arcScale(mode) {
  return mode === 2 ? ARC_SCALE.steam : ARC_SCALE.boiler;
}

/**
 * The left arc's props for the Stage: { min, max, value, setpoint, moving }. `moving` (honey) while
 * the reading is more than READY_BAND away from the target, on either side: climbing toward the
 * tick, or above it and cooling back. Cream at the target. No target: no tick, cream.
 *
 * @param {object} p
 * @param {number} p.mode the machine mode
 * @param {number} p.current the boiler reading
 * @param {number} p.target the mode's target; 0 or missing means none
 */
export function boilerArc({ mode, current, target }) {
  const value = num(current);
  const t = num(target);
  const setpoint = t !== null && t > 0 ? t : null;
  const moving = value !== null && setpoint !== null && Math.abs(value - setpoint) > READY_BAND;
  return { ...arcScale(mode), value, setpoint, moving };
}
