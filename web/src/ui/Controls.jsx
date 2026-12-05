import { Glyph } from './Glyph.jsx';

const DEFAULT_SIZE = { primary: 76, secondary: 56, quiet: 44 };

/**
 * Outline circular control, exactly as on the panel (spec 2.3, 5.1): primary = 2 px rust ring,
 * secondary = 1.5 px scale ring, quiet = 1.5 px grad ring; 2 px ink glyph. Disabled: ring and glyph
 * in grad. Press: fill `press` and scale .97 on pointer down. The hit area is never below 44 px.
 *
 * @param {object} props
 * @param {string} props.glyph a Glyph name: play, stop, check, flush, adjust, plus, minus, back ...
 * @param {'primary'|'secondary'|'quiet'} [props.kind='primary']
 * @param {number} [props.size] ring diameter in px. Spec: desktop primary 80, panel/editor 76,
 *   phone primary 64, secondary 56 (desktop) / 44 (phone), stepper 36
 * @param {preact.ComponentChildren} [props.label] visible caption under the ring (Nunito 600 16
 *   roast). Without it, pass `ariaLabel`.
 * @param {string} [props.ariaLabel] accessible name when there is no visible label
 * @param {boolean} [props.disabled]
 * @param {string} [props.href] renders a link instead of a button
 * @param {(e: Event) => void} [props.onClick]
 * @param {string} [props.className]
 */
export function ActionCircle({
  glyph,
  kind = 'primary',
  size,
  label,
  ariaLabel,
  disabled = false,
  href,
  onClick,
  type = 'button',
  className = '',
  ...rest
}) {
  const d = size ?? DEFAULT_SIZE[kind] ?? 56;
  const content = (
    <>
      <span className='am-circle__ring'>
        <Glyph name={glyph} />
      </span>
      {label ? <span className='am-circle__label'>{label}</span> : null}
    </>
  );
  const props = {
    className: `am-circle am-circle--${kind} ${className}`,
    style: { '--d': `${d}px` },
    'aria-label': label ? undefined : ariaLabel,
    ...rest,
  };
  if (href && !disabled) {
    return (
      <a href={href} onClick={onClick} {...props}>
        {content}
      </a>
    );
  }
  return (
    <button type={type} disabled={disabled} onClick={onClick} {...props}>
      {content}
    </button>
  );
}

/**
 * The one text action per view (spec 5.1): an outline pill, 44 px tall, 1.5 px ink border,
 * Nunito 600 16 ink. Typically "Save", "Save changes", "Continue", "Brew anyway".
 *
 * @param {object} props
 * @param {string} [props.href]
 * @param {'button'|'submit'} [props.type='button']
 * @param {boolean} [props.disabled]
 * @param {string} [props.className]
 */
export function Pill({ href, type = 'button', disabled, className = '', children, ...rest }) {
  if (href && !disabled) {
    return (
      <a href={href} className={`am-pill ${className}`} {...rest}>
        {children}
      </a>
    );
  }
  return (
    <button type={type} disabled={disabled} className={`am-pill ${className}`} {...rest}>
      {children}
    </button>
  );
}

/**
 * Every other action is a text link (spec 5.1): Nunito 600 15 roast, underline 1.5 px at 35%,
 * offset 4. Destructive links are rust. Renders <a> with href, else <button>.
 *
 * @param {object} props
 * @param {string} [props.href]
 * @param {'roast'|'rust'|'ink'} [props.tone='roast'] rust for destructive actions only
 * @param {boolean} [props.disabled]
 * @param {string} [props.className]
 */
export function TextLink({
  href,
  tone = 'roast',
  type = 'button',
  disabled,
  className = '',
  children,
  ...rest
}) {
  const cls = `am-link am-link--${tone} ${className}`;
  if (href && !disabled) {
    return (
      <a href={href} className={cls} {...rest}>
        {children}
      </a>
    );
  }
  return (
    <button type={type} disabled={disabled} className={cls} {...rest}>
      {children}
    </button>
  );
}
