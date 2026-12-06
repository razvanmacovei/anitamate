// Fraunces numerals in fixed cells (plan 2.6): Fraunces has no tabular figures, so every digit sits
// in a 0.56 em cell and "." / ":" in a 0.27 em cell; live values never shiver. Units are small
// Nunito 400 words in latte, 0.28 x the numeral's size (at least 13 px), 0.28 of their own size
// after the digits,
// sitting on the numerals' baseline; on numerals from 28 px up a unit with a descender ("g") is
// lifted by up to 0.24 x its own size so it never drops below that baseline. Temperatures on the hero use the hairline degree
// ring (`deg`) instead of "°C".

const PLACEHOLDER = '-';
const DESCENDER = /[gjpqy]/;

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

// The hairline degree ring: r 0.046 em, 1.5 px, centre 0.655 em above the baseline, 0.035 em
// right of the digits. Drawn in em so it scales with the numeral.
function DegreeRing() {
  return (
    <svg className='deg' viewBox='0 0 1 1' aria-hidden='true' focusable='false'>
      <circle cx='0.5' cy='0.5' r='0.36' fill='none' stroke='currentColor' />
    </svg>
  );
}

function Figure({ value, decimals, unit, deg }) {
  const text = formatFigure(value, decimals);
  const lifted = unit && DESCENDER.test(unit);
  return (
    <>
      {cells(text)}
      {deg && text !== PLACEHOLDER ? (
        <>
          <DegreeRing />
          <span className='sr-only'>°</span>
        </>
      ) : null}
      {unit ? (
        <>
          <span className='sr-only'> </span>
          <span className={lifted ? 'u u--lift' : 'u'}>{unit}</span>
        </>
      ) : null}
    </>
  );
}

function sizeStyle(size, unitSize, unitScale, style) {
  if (!size && !unitSize && !unitScale) return style;
  const out = { ...style };
  if (size) out.fontSize = `${size}px`;
  if (unitSize) out['--am-unit-size'] = `${unitSize}px`;
  if (unitScale) out['--am-unit-scale'] = String(unitScale);
  return out;
}

/**
 * One figure: "93" with a degree ring, "36 g", "27 s".
 *
 * Size and colour come from the class (`text-hero`, `text-pair`, `text-figure`, `text-figure-sm`,
 * `text-cream`, `text-latte`) or from `size`. The unit is always latte.
 *
 * @param {object} props
 * @param {number|string|null} props.value number, preformatted string, or null for "-"
 * @param {number} [props.decimals=0] used when value is a number
 * @param {string} [props.unit] "g", "s", "bar", "g/s", "%", "ml/s"
 * @param {boolean} [props.deg] hairline degree ring after the digits (hero temperatures)
 * @param {boolean} [props.dim] the travelling hero: cream at 72 % (only at 24 px and up)
 * @param {number} [props.size] font size in px when no text-* class fits
 * @param {number} [props.unitScale=0.28] unit size as a fraction of the numeral size
 * @param {number} [props.unitSize] unit size in px (overrides unitScale)
 * @param {'span'|'div'} [props.as='span']
 * @param {string} [props.className]
 * @param {string} [props.label] accessible text, when the visual figure is not enough
 */
export function Numeral({
  value,
  decimals = 0,
  unit,
  deg = false,
  dim = false,
  size,
  unitScale,
  unitSize,
  as: Tag = 'span',
  className = '',
  style,
  label,
  ...rest
}) {
  return (
    <Tag
      className={`am-num ${dim ? 'am-num--dim' : ''} ${className}`}
      style={sizeStyle(size, unitSize, unitScale, style)}
      aria-label={label}
      {...rest}
    >
      <Figure value={value} decimals={decimals} unit={unit} deg={deg} />
    </Tag>
  );
}

/**
 * Two or more figures side by side: "27 s | 31.0 g".
 * The divider (1.5 px `line`, 0.65 em tall, ending on the baseline) is for the hero pair while
 * brewing and done; its units are 20 px (16 on phones). Everywhere else pass `separator={false}`:
 * figures are then spaced by 0.7 em and units follow the numeral size.
 *
 * @param {object} props
 * @param {{value: number|string|null, unit?: string, decimals?: number, className?: string}[]} props.items
 *   an item's className colours that figure only (e.g. 'text-sage' for seconds in the window)
 * @param {boolean} [props.separator=true]
 * @param {number} [props.size]
 * @param {number} [props.unitSize] unit size in px; the hero pair defaults to 20 / 16
 * @param {string} [props.className]
 */
export function Pair({
  items,
  separator = true,
  size,
  unitSize,
  as: Tag = 'span',
  className = '',
  style,
  ...rest
}) {
  return (
    <Tag
      className={`am-num ${separator ? 'am-num--pair' : ''} ${className}`}
      style={sizeStyle(size, unitSize, undefined, style)}
      {...rest}
    >
      {items.map((item, index) => (
        <span key={index} className={item.className}>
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
