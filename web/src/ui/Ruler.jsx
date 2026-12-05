import { COLORS } from './tokens.js';

/**
 * Progress ruler (spec 2.3, 4.6, 5.3): a 2 px grad track, a 4 px ink lit part, quiet ticks below,
 * a 3 px rust target end and an optional ink phase mark above. Used for the brew progress, the
 * autotune and update progress, and the setup wizard steps.
 *
 * @param {object} props
 * @param {number} props.value 0..1 lit fraction (clamped)
 * @param {number} [props.width=300] track length in px (desktop 300, panel 240)
 * @param {number[]} [props.ticks=[0.25, 0.5, 0.75]]
 * @param {number|null} [props.phase] fraction of the phase boundary mark
 * @param {boolean} [props.target=true] draw the rust target end
 * @param {number} [props.k=1] stroke scale
 * @param {preact.ComponentChildren} [props.label] figure after the target, e.g. <Numeral 36 g>
 * @param {string} [props.ariaLabel] e.g. "31.2 of 36 g"; rendered as a progressbar
 * @param {string} [props.className]
 */
export function Ruler({
  value,
  width = 300,
  ticks = [0.25, 0.5, 0.75],
  phase = null,
  target = true,
  k = 1,
  label,
  ariaLabel,
  className = '',
}) {
  const f = Math.max(0, Math.min(1, Number.isFinite(value) ? value : 0));
  const pad = 4 * k;
  const h = 24 * k;
  const y = 12 * k;
  const x0 = pad;
  const x1 = pad + width;
  const lit = x0 + (x1 - x0) * f;
  return (
    <span
      className={`am-ruler ${className}`}
      role={ariaLabel ? 'progressbar' : undefined}
      aria-label={ariaLabel}
      aria-valuemin={ariaLabel ? 0 : undefined}
      aria-valuemax={ariaLabel ? 100 : undefined}
      aria-valuenow={ariaLabel ? Math.round(f * 100) : undefined}
    >
      <svg
        width={width + 2 * pad}
        height={h}
        viewBox={`0 0 ${width + 2 * pad} ${h}`}
        aria-hidden='true'
      >
        <line
          x1={x0}
          y1={y}
          x2={x1}
          y2={y}
          stroke={COLORS.grad}
          stroke-width={2 * k}
          stroke-linecap='round'
        />
        {f > 0 && (
          <line
            x1={x0}
            y1={y}
            x2={lit}
            y2={y}
            stroke={COLORS.ink}
            stroke-width={4 * k}
            stroke-linecap='round'
          />
        )}
        {ticks.map(m => {
          const x = x0 + (x1 - x0) * m;
          return (
            <line
              key={m}
              x1={x}
              y1={y + 6 * k}
              x2={x}
              y2={y + 12 * k}
              stroke={COLORS.scale}
              stroke-width={2 * k}
              stroke-linecap='round'
            />
          );
        })}
        {target && (
          <line
            x1={x1}
            y1={y - 10 * k}
            x2={x1}
            y2={y + 10 * k}
            stroke={COLORS.rust}
            stroke-width={3 * k}
            stroke-linecap='round'
          />
        )}
        {Number.isFinite(phase) && (
          <line
            x1={x0 + (x1 - x0) * phase}
            y1={y - 10 * k}
            x2={x0 + (x1 - x0) * phase}
            y2={y - 4 * k}
            stroke={COLORS.ink}
            stroke-width={2 * k}
            stroke-linecap='round'
          />
        )}
      </svg>
      {label != null && <span className='am-ruler__label'>{label}</span>}
    </span>
  );
}
