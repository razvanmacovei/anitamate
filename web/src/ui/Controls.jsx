import { Glyph } from './Glyph.jsx';

// Glyph size in a 72 px disc (the prototype's GLYPH table); scaled with the disc.
const DISC_GLYPH = {
  play: 30,
  stop: 30,
  stopLine: 28,
  check: 28,
  chevR: 28,
  next: 28,
  restart: 28,
  power: 28,
  flush: 32,
  jug: 32,
  info: 28,
};
// Old kinds of the "Manometer" ActionCircle, mapped onto the v3 Disc.
const KIND = { primary: 'solid', secondary: 'glass', quiet: 'glass' };

const asText = node => (typeof node === 'string' || typeof node === 'number' ? String(node) : null);

/**
 * The Disc (plan 3, spec v3): one solid cream circle for the main action, glass for everything that
 * is not ready yet. Same grammar as the panel: solid = the next step (deep glyph, 2 px); glass =
 * cream 14 % with a cream glyph (1.8 px); stop = glass with the outlined square; progress = glass
 * with a cream core growing with `progress` (honey with `queued`). Drawn 72 px (64 on phones),
 * touched 88 px. Press: scale .97 and a deep veil. No caption under it: `label` is the accessible
 * name; `hint` shows a latte word under the disc on hover and keyboard focus (desktop).
 *
 * Exported as `Disc` and, for the pages not rebuilt yet, as `ActionCircle`
 * (kind primary = solid, secondary and quiet = glass).
 *
 * @param {object} props
 * @param {string} [props.glyph] a Glyph name: play, stopLine, check, flush, power, restart, chevR
 *   (omit for a bare progress disc)
 * @param {'solid'|'glass'|'stop'|'progress'|'primary'|'secondary'|'quiet'} [props.kind='solid']
 * @param {number} [props.progress] 0..1, the core of a progress disc
 * @param {boolean} [props.queued] the core turns honey (a shot queued until the boiler is ready)
 * @param {number} [props.size] diameter in px; default 72 desktop, 64 phone
 * @param {preact.ComponentChildren} [props.label] accessible name (not drawn)
 * @param {string} [props.ariaLabel] same as label, for string-only call sites
 * @param {preact.ComponentChildren} [props.hint] latte word under the disc on hover and focus
 * @param {boolean} [props.disabled]
 * @param {string} [props.href] renders a link instead of a button
 * @param {(e: Event) => void} [props.onClick]
 * @param {string} [props.className]
 */
export function ActionCircle({
  glyph,
  kind = 'solid',
  progress,
  queued = false,
  size,
  label,
  ariaLabel,
  hint,
  disabled = false,
  href,
  onClick,
  type = 'button',
  className = '',
  style,
  ...rest
}) {
  const k = KIND[kind] ?? kind;
  const icon = k === 'stop' && !glyph ? 'stopLine' : glyph;
  const textLabel = asText(label) ?? ariaLabel;
  const core = k === 'progress' ? Math.max(0, Math.min(1, Number(progress) || 0)) : 0;
  const cssSize = size ? { '--d': `${size}px` } : null;
  const content = (
    <>
      <span className='am-disc__face' aria-hidden='true'>
        {k === 'progress' && core > 0.01 && (
          <span
            className={`am-disc__core ${queued ? 'am-disc__core--queued' : ''}`}
            style={{ transform: `scale(${core})` }}
          />
        )}
        {icon && (
          <Glyph
            name={icon}
            size={DISC_GLYPH[icon] ?? 26}
            strokeWidth={k === 'solid' ? 2 : 1.8}
            className='am-disc__glyph'
            style={{ '--g0': DISC_GLYPH[icon] ?? 26 }}
          />
        )}
      </span>
      {label != null && !asText(label) && <span className='sr-only'>{label}</span>}
      {hint != null && (
        <span className='am-disc__hint' aria-hidden='true'>
          {hint}
        </span>
      )}
    </>
  );
  const props = {
    className: `am-disc am-disc--${k} ${className}`,
    style: cssSize ? { ...cssSize, ...style } : style,
    'aria-label': textLabel || undefined,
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

export const Disc = ActionCircle;

/**
 * A bare glyph that acts (plan 3): − + ‹ › flush, adjust, power, more. 26 px latte by default, a
 * glass disc (1.15 x the glyph) appears behind it only while pressed or hovered; 44 px hit area.
 *
 * @param {object} props
 * @param {string} props.glyph
 * @param {string} props.label accessible name (required: there is no visible word)
 * @param {number} [props.size=26] glyph size in px
 * @param {number} [props.strokeWidth=1.6]
 * @param {'latte'|'cream'|'honey'} [props.tone='latte']
 * @param {boolean} [props.pressed] keeps the glass disc (a toggled state); sets aria-pressed
 * @param {boolean} [props.disabled]
 * @param {string} [props.href]
 * @param {(e: Event) => void} [props.onClick]
 * @param {string} [props.className]
 */
export function GlyphButton({
  glyph,
  label,
  ariaLabel,
  size = 26,
  strokeWidth = 1.6,
  tone = 'latte',
  pressed,
  disabled = false,
  href,
  onClick,
  type = 'button',
  className = '',
  style,
  ...rest
}) {
  const props = {
    className: `am-gbtn am-gbtn--${tone} ${className}`,
    style: { '--gs': `${size}px`, ...style },
    'aria-label': label ?? ariaLabel,
    'data-pressed': pressed ? 'true' : undefined,
    ...rest,
  };
  const content = <Glyph name={glyph} size={size} strokeWidth={strokeWidth} />;
  if (href && !disabled) {
    return (
      <a href={href} onClick={onClick} {...props}>
        {content}
      </a>
    );
  }
  return (
    <button
      type={type}
      disabled={disabled}
      onClick={onClick}
      aria-pressed={pressed == null ? undefined : pressed ? 'true' : 'false'}
      {...props}
    >
      {content}
    </button>
  );
}

/**
 * The Capsule (plan 3): `solid` = cream fill, deep Nunito 17, for the one main action of a view
 * (Save, Continue, Brew anyway); `glass` = cream 14 %, cream text, for a secondary action that
 * needs a shape. 44 px tall. Exported as `Capsule` and, for existing pages, as `Pill`.
 *
 * @param {object} props
 * @param {'solid'|'glass'} [props.kind='solid']
 * @param {string} [props.href]
 * @param {'button'|'submit'} [props.type='button']
 * @param {boolean} [props.disabled]
 * @param {string} [props.className]
 */
export function Pill({
  kind = 'solid',
  href,
  type = 'button',
  disabled,
  className = '',
  children,
  ...rest
}) {
  const cls = `am-pill am-pill--${kind === 'glass' ? 'glass' : 'solid'} ${className}`;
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

export const Capsule = Pill;

const LINK_TONE = { roast: 'latte', ink: 'cream', rust: 'danger' };

/**
 * Every other action is a word (plan 3). Standalone: latte Nunito 16, cream on hover, a glass
 * capsule while pressed, no underline. `inline` (inside running text): a 1 px underline in `line`
 * at 3 px offset. `tone='danger'` = coral (Delete, Forget). Renders <a> with href, else <button>.
 *
 * @param {object} props
 * @param {string} [props.href]
 * @param {'latte'|'cream'|'honey'|'danger'|'roast'|'ink'|'rust'} [props.tone='latte']
 *   (roast, ink, rust: old names for latte, cream, danger)
 * @param {boolean} [props.inline] underlined link inside a sentence
 * @param {boolean} [props.disabled]
 * @param {string} [props.className]
 */
export function TextLink({
  href,
  tone = 'latte',
  inline = false,
  type = 'button',
  disabled,
  className = '',
  children,
  ...rest
}) {
  const t = LINK_TONE[tone] ?? tone;
  const cls = `am-link am-link--${t} ${inline ? 'am-link--inline' : ''} ${className}`;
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
