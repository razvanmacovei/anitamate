import { Numeral } from '../../ui/Numeral.jsx';

/**
 * A centred row of figures with a latte word under each (plan 7.3): the shot pages' summary,
 * never tiles or cards. Used by the history detail, the analyzer and the statistics summary.
 *
 * @param {object} props
 * @param {{value: number|string|null, unit?: string, decimals?: number, label: string,
 *   className?: string, deg?: boolean}[]} props.items
 * @param {number} [props.size=26] numeral size in px
 * @param {string} [props.className]
 */
export function FigureRow({ items, size = 26, className = '' }) {
  const shown = items.filter(Boolean);
  if (shown.length === 0) return null;
  return (
    <dl className={`flex flex-wrap items-start justify-center gap-x-10 gap-y-6 ${className}`}>
      {shown.map(item => (
        <div key={item.label} className='flex min-w-[4.5rem] flex-col-reverse items-center gap-1.5'>
          <dt className='text-small text-latte text-center'>{item.label}</dt>
          <dd className='m-0'>
            <Numeral
              value={item.value}
              decimals={item.decimals ?? 0}
              unit={item.unit}
              deg={item.deg}
              size={size}
              className={item.className ?? 'text-cream'}
            />
          </dd>
        </div>
      ))}
    </dl>
  );
}

/**
 * Five 6 px dots for a 0 to 5 rating: cream filled up to the rating, `hair` after it (plan 7.3).
 *
 * @param {object} props
 * @param {number} props.value
 * @param {string} props.label accessible name, e.g. "Rated 4 of 5"
 * @param {string} [props.className]
 */
export function RatingDots({ value, label, className = '' }) {
  const n = Math.max(0, Math.min(5, Math.round(value || 0)));
  return (
    <span role='img' aria-label={label} className={`inline-flex items-center gap-1 ${className}`}>
      {[1, 2, 3, 4, 5].map(i => (
        <span
          key={i}
          aria-hidden='true'
          className={`block size-1.5 rounded-full ${i <= n ? 'bg-cream' : 'bg-hair'}`}
        />
      ))}
    </span>
  );
}
