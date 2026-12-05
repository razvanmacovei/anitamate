import { COLORS } from './tokens.js';

/**
 * A typographic list row (spec 5.4, 5.5): content left, a trailing element (sparkline, figures,
 * link) right, 12 px vertical padding, no dividers. The selected / current row carries a
 * 4 x 22 px rust index 18 px left of the content. On fine pointers an interactive row lights
 * porcelain on hover (150 ms).
 *
 * Renders <a> with `href`, <button> with `onClick`, else <div>.
 *
 * @param {object} props
 * @param {string} [props.href]
 * @param {(e: Event) => void} [props.onClick]
 * @param {boolean} [props.selected] shows the rust index; also sets aria-current
 * @param {preact.ComponentChildren} [props.trailing]
 * @param {'start'|'center'} [props.align='center'] vertical alignment of trailing
 * @param {string} [props.className]
 */
export function ListRow({
  href,
  onClick,
  selected = false,
  trailing,
  align = 'center',
  className = '',
  children,
  ...rest
}) {
  const interactive = !!(href || onClick);
  const cls = `am-row ${interactive ? 'am-row--interactive' : ''} ${align === 'start' ? 'items-start' : 'items-center'} ${className}`;
  const body = (
    <>
      {selected && <span className='am-row__index' aria-hidden='true' />}
      <span className='am-row__main'>{children}</span>
      {trailing != null && <span className='am-row__trailing'>{trailing}</span>}
    </>
  );
  if (href) {
    return (
      <a
        href={href}
        onClick={onClick}
        className={cls}
        aria-current={selected ? 'true' : undefined}
        {...rest}
      >
        {body}
      </a>
    );
  }
  if (onClick) {
    return (
      <button
        type='button'
        onClick={onClick}
        className={cls}
        aria-current={selected ? 'true' : undefined}
        {...rest}
      >
        {body}
      </button>
    );
  }
  return (
    <div className={cls} {...rest}>
      {body}
    </div>
  );
}

/**
 * A small trace on a baseline (spec 5.4: 86 x 34, 1.8 px roast on a 1.5 px grad baseline; history
 * rows use ink). Points are y values evenly spaced in x, or [x, y] pairs.
 *
 * @param {object} props
 * @param {(number|[number, number])[]} props.points
 * @param {number} [props.width=86]
 * @param {number} [props.height=34]
 * @param {number} [props.max] y value at the top; defaults to the data maximum (min 1)
 * @param {number} [props.xMax] x value at the right edge for [x, y] pairs; defaults to the last x
 * @param {'roast'|'ink'|'caramel'} [props.tone='roast']
 * @param {string} [props.label] accessible label; decorative when omitted
 */
export function Sparkline({
  points = [],
  width = 86,
  height = 34,
  max,
  xMax,
  tone = 'roast',
  label,
  className = '',
}) {
  const pairs = points.map((p, i) => (Array.isArray(p) ? p : [i, p]));
  const base = height - 3;
  const top = 3;
  const lastX = xMax ?? (pairs.length ? pairs[pairs.length - 1][0] : 1);
  const firstX = pairs.length ? pairs[0][0] : 0;
  const peak = max ?? Math.max(1, ...pairs.map(p => p[1]));
  const sx = x => 1 + ((x - firstX) / (lastX - firstX || 1)) * (width - 2);
  const sy = y => base - (Math.max(0, Math.min(peak, y)) / peak) * (base - top);
  const d = pairs.map(([x, y]) => `${sx(x).toFixed(1)},${sy(y).toFixed(1)}`).join(' ');
  return (
    <svg
      width={width}
      height={height}
      viewBox={`0 0 ${width} ${height}`}
      className={`am-sparkline ${className}`}
      role={label ? 'img' : undefined}
      aria-label={label}
      aria-hidden={label ? undefined : 'true'}
    >
      <line x1='0' y1={base} x2={width} y2={base} stroke={COLORS.grad} stroke-width='1.5' />
      {pairs.length > 1 && (
        <polyline
          points={d}
          fill='none'
          stroke={COLORS[tone] ?? COLORS.roast}
          stroke-width='1.8'
          stroke-linejoin='round'
          stroke-linecap='round'
        />
      )}
    </svg>
  );
}
