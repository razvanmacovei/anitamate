import { useId, useMemo } from 'preact/hooks';
import { COLORS } from '../tokens.js';
import { AXIS_MAX, profileTimeline } from './profileModel.js';

const SAMPLES = 64;

/**
 * The profile's pressure (or flow, or power) over time as the panel draws it (prototype
 * `profileArt`): each phase on its own scale (0..1), a short tail after the last phase, and a
 * first-order lag so the steps read as the soft curve the puck sees. Returns [t, v] in 0..1 x 0..1.
 */
export function artCurve(phases) {
  const timeline = profileTimeline(phases);
  const duration = Math.max(1, timeline.duration);
  const end = duration * 1.15;
  const at = t => {
    for (const p of timeline.phases) {
      if (t > p.end) continue;
      const max = AXIS_MAX[p.kind] ?? 12;
      const pts = p.points;
      for (let k = 1; k < pts.length; k++) {
        const [t0, v0] = pts[k - 1];
        const [t1, v1] = pts[k];
        if (t <= t1) {
          const v = t1 > t0 ? v0 + ((v1 - v0) * (t - t0)) / (t1 - t0) : v1;
          return Math.max(0, Math.min(1, v / max));
        }
      }
    }
    const last = timeline.phases[timeline.phases.length - 1];
    if (!last) return 0;
    const v = last.points[last.points.length - 1][1];
    return Math.max(0, Math.min(1, v / (AXIS_MAX[last.kind] ?? 12)));
  };
  const tau = Math.max(0.6, duration * 0.03);
  const dt = end / SAMPLES;
  const out = [];
  let smooth = 0;
  for (let i = 0; i <= SAMPLES; i++) {
    const t = i * dt;
    smooth += (at(t) - smooth) * (i ? 1 - Math.exp(-dt / tau) : 0);
    out.push([t / end, smooth]);
  }
  return out;
}

/**
 * The profile's art (plan 7.2, prototype `profileArt`): the profile picture clipped to a circle
 * when there is one, otherwise a cream 7 % disc with the honey curve and its honey 28 % to 0 area.
 * Decorative (the name next to it says which profile it is).
 *
 * @param {object} props
 * @param {object[]} [props.phases] the profile's phases (for the curve)
 * @param {string|null} [props.image] a data URL or URL of the profile picture
 * @param {number} [props.size=48] diameter in px
 * @param {string} [props.className]
 */
export function ProfileArt({ phases, image, size = 48, className = '' }) {
  const uid = useId().replace(/[^a-zA-Z0-9_-]/g, '');
  const curve = useMemo(() => (image ? null : artCurve(phases)), [phases, image]);
  if (image) {
    return (
      <img
        src={image}
        alt=''
        width={size}
        height={size}
        className={`pf-art pf-art--image ${className}`}
        style={{ width: `${size}px`, height: `${size}px` }}
      />
    );
  }
  // The panel's geometry on a 100 x 100 disc: the curve spans 66 % of the radius each side, from
  // 36 % above the centre (full scale) to 44 % below it (zero).
  const x0 = 50 - 33;
  const x1 = 50 + 33;
  const y0 = 50 - 18;
  const y1 = 50 + 22;
  const X = u => (x0 + (x1 - x0) * u).toFixed(2);
  const Y = v => (y1 - (y1 - y0) * v).toFixed(2);
  const d = curve.map(([u, v], i) => `${i ? 'L' : 'M'}${X(u)} ${Y(v)}`).join('');
  const stroke = size >= 96 ? 2 : 1.5;
  return (
    <svg
      viewBox='0 0 100 100'
      width={size}
      height={size}
      className={`pf-art ${className}`}
      aria-hidden='true'
      focusable='false'
    >
      <defs>
        <linearGradient id={`pfa${uid}`} x1='0' y1='0' x2='0' y2='1'>
          <stop offset='0' stop-color={COLORS.honey} stop-opacity='0.28' />
          <stop offset='1' stop-color={COLORS.honey} stop-opacity='0' />
        </linearGradient>
      </defs>
      <circle cx='50' cy='50' r='50' fill={COLORS.cream} fill-opacity='0.07' />
      <path d={`${d}L${x1} ${y1}L${x0} ${y1}Z`} fill={`url(#pfa${uid})`} />
      <path
        d={d}
        fill='none'
        stroke={COLORS.honey}
        stroke-width={stroke}
        stroke-linejoin='round'
        stroke-linecap='round'
        vector-effect='non-scaling-stroke'
      />
    </svg>
  );
}
