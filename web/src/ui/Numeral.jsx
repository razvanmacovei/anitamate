// Fraunces numerals in fixed cells (spec 2.2): Fraunces has no tabular figures, so every digit sits
// in a 0.56 em cell and "." / ":" in a 0.26 em cell. Live values then never shiver. Units are a
// separate Nunito 600 label in haze at max(0.36 em, 12 px), baseline aligned, 0.14 em gap.

const PLACEHOLDER = '-';

/** Formats a number for a Numeral: fixed decimals, "." as the separator (as on the panel). */
export function formatFigure(value, decimals = 0) {
  if (value === null || value === undefined || value === '') return PLACEHOLDER;
  if (typeof value === 'string') return value;
  if (!Number.isFinite(value)) return PLACEHOLDER;
  return value.toFixed(decimals);
}

function cells(text) {
  const out = [];
  for (let i = 0; i < text.length; i++) {
    const c = text[i];
    if (c >= '0' && c <= '9') out.push(<i key={i}>{c}</i>);
    else if (c === '.' || c === ':' || c === ',')
      out.push(
        <i key={i} className='p'>
          {c}
        </i>,
      );
    else if (c === '-' || c === '−')
      out.push(
        <i key={i} className='m'>
          {c}
        </i>,
      );
    else out.push(c);
  }
  return out;
}

function Figure({ value, decimals, unit }) {
  return (
    <>
      {cells(formatFigure(value, decimals))}
      {unit ? (
        <>
          <span className='sr-only'> </span>
          <span className='u'>{unit}</span>
        </>
      ) : null}
    </>
  );
}

/**
 * One figure: "92.6 °C", "36 g".
 *
 * Size and colour come from the class: `text-hero`, `text-arc`, `text-figure`, `text-h1` ...
 * and `text-ink` / `text-roast`. The unit is always haze.
 *
 * @param {object} props
 * @param {number|string|null} props.value number, preformatted string, or null for "-"
 * @param {number} [props.decimals=0] used when value is a number
 * @param {string} [props.unit] "g", "s", "°C", "bar", "g/s", "%"
 * @param {number} [props.size] font size in px when no text-* class fits
 * @param {'span'|'div'} [props.as='span']
 * @param {string} [props.className]
 * @param {string} [props.label] accessible text, when the visual figure is not enough
 */
export function Numeral({
  value,
  decimals = 0,
  unit,
  size,
  as: Tag = 'span',
  className = '',
  style,
  label,
}) {
  return (
    <Tag
      className={`am-num ${className}`}
      style={size ? { fontSize: `${size}px`, ...style } : style}
      aria-label={label}
    >
      <Figure value={value} decimals={decimals} unit={unit} />
    </Tag>
  );
}

/**
 * Two or more figures side by side: "32 s | 36 g".
 * The "|" separator (2 px scale, 0.6 em tall) is for the live hero pair only (spec 2.3, 8).
 * Everywhere else pass `separator={false}`: figures are then spaced by 0.7 em.
 *
 * @param {object} props
 * @param {{value: number|string|null, unit?: string, decimals?: number}[]} props.items
 * @param {boolean} [props.separator=true]
 * @param {number} [props.size]
 * @param {string} [props.className]
 */
export function Pair({ items, separator = true, size, as: Tag = 'span', className = '', style }) {
  return (
    <Tag
      className={`am-num ${className}`}
      style={size ? { fontSize: `${size}px`, ...style } : style}
    >
      {items.map((item, index) => (
        <span key={index}>
          {index > 0 &&
            (separator ? (
              <>
                <b className='sep' aria-hidden='true' />
                <span className='sr-only'>, </span>
              </>
            ) : (
              <span className='gap'>
                <span className='sr-only'> </span>
              </span>
            ))}
          <Figure value={item.value} decimals={item.decimals ?? 0} unit={item.unit} />
        </span>
      ))}
    </Tag>
  );
}
