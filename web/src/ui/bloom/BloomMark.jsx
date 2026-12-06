import { reachOf, shape } from './bloom.js';

// A half-open flower (no turn, no heart), computed once with the canvas's geometry. At the resting
// openness the 7 petals sit almost on top of each other and a small mark reads as one blurred
// ball; at 0.62 every petal shows its own edge, so the mark reads as the Bloom at any size.
const P = 0.62;
const GEOMETRY = shape(P, 0, 1);
const R = Math.ceil(reachOf(P)) + 1;
const VIEWBOX = `${240 - R} ${240 - R} ${2 * R} ${2 * R}`;
const f = n => Math.round(n * 100) / 100;

/**
 * The static Bloom (plan 4.3): the flower as 7 translucent cream circles in an SVG.
 * The header mark next to "AnitaMate", above empty states, on the 404 page and the setup wizard's
 * first step. No canvas, no motion. Decorative unless `title` is given.
 *
 * @param {object} props
 * @param {number} [props.size=64] rendered box in px (16 to 96)
 * @param {number} [props.fill=0.14] per-petal alpha; small marks (under 32 px) read better at 0.2
 * @param {string} [props.title] accessible name; omit for decorative marks
 * @param {string} [props.className]
 */
export function BloomMark({ size = 64, fill = 0.14, title, className = '' }) {
  return (
    <svg
      viewBox={VIEWBOX}
      width={size}
      height={size}
      className={`am-bloom-mark ${className}`}
      role={title ? 'img' : undefined}
      aria-label={title || undefined}
      aria-hidden={title ? undefined : 'true'}
      focusable='false'
    >
      <g fill='currentColor' fill-opacity={fill}>
        {GEOMETRY.petals.map((c, i) => (
          <circle key={i} cx={f(c.x)} cy={f(c.y)} r={f(c.r)} />
        ))}
      </g>
    </svg>
  );
}
