import { COLORS } from './tokens.js';

/**
 * Progress ruler (plan 3): the remaining part a 1.5 px `hair` line, the done part 2 px cream, a 2 px
 * honey tick at the target end and an optional cream phase mark above. No ticks unless asked. Used
 * for the autotune, pump calibration and update progress.
 *
 * @param {object} props
 * @param {number} props.value 0..1 lit fraction (clamped)
 * @param {number} [props.width=300] track length in px (desktop 300, panel 240)
 * @param {number[]} [props.ticks=[]] quiet `hair` ticks under the line
 * @param {number|null} [props.phase] fraction of the phase boundary mark
 * @param {boolean} [props.target=true] draw the honey target tick
 * @param {number} [props.k=1] stroke scale
 * @param {preact.ComponentChildren} [props.label] figure after the target, e.g. <Numeral 36 g>
 * @param {string} [props.ariaLabel] e.g. "31.2 of 36 g"; rendered as a progressbar
 * @param {string} [props.className]
 */
export function Ruler({
  value,
  width = 300,
  ticks = [],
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
          stroke={COLORS.hair}
          stroke-width={1.5 * k}
          stroke-linecap='round'
        />
        {f > 0 && (
          <line
            x1={x0}
            y1={y}
            x2={lit}
            y2={y}
            stroke={COLORS.cream}
            stroke-width={2 * k}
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
              stroke={COLORS.hair}
              stroke-width={1 * k}
              stroke-linecap='round'
            />
          );
        })}
        {target && (
          <line
            x1={x1}
            y1={y - 7 * k}
            x2={x1}
            y2={y + 7 * k}
            stroke={COLORS.honey}
            stroke-width={2 * k}
            stroke-linecap='round'
          />
        )}
        {Number.isFinite(phase) && (
          <line
            x1={x0 + (x1 - x0) * phase}
            y1={y - 10 * k}
            x2={x0 + (x1 - x0) * phase}
            y2={y - 4 * k}
            stroke={COLORS.cream}
            stroke-width={1.5 * k}
            stroke-linecap='round'
          />
        )}
      </svg>
      {label != null && <span className='am-ruler__label'>{label}</span>}
    </span>
  );
}
