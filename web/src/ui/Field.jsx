import { useId } from 'preact/hooks';
import { Glyph } from './Glyph.jsx';
import { GlyphButton } from './Controls.jsx';
import { Numeral, formatFigure } from './Numeral.jsx';

/**
 * A settings / editor row (plan 3): label (Nunito 17 cream) and optional help (16 latte) on the
 * left, the control on the right, inside the centred column; under 600 px the row is a centred
 * stack (label, help, control; a switch too). 16 px vertical padding, no lines between rows.
 *
 * Pass `id` to tie the label to the control (give the control the same id); otherwise one is
 * generated and handed to a render-prop child: `{id => <Input id={id} />}`.
 *
 * @param {object} props
 * @param {preact.ComponentChildren} props.label
 * @param {preact.ComponentChildren} [props.help]
 * @param {preact.ComponentChildren} [props.error] coral sentence under the help
 * @param {string} [props.id]
 * @param {'row'|'stack'} [props.layout='row'] stack = control under the label, full width
 * @param {string} [props.className]
 * @param {preact.ComponentChildren | ((id: string) => preact.ComponentChildren)} props.children
 */
export function Field({ label, help, error, id, layout = 'row', className = '', children }) {
  const generated = useId();
  const fieldId = id ?? `f${generated}`;
  const helpId = help || error ? `${fieldId}-help` : undefined;
  const control = typeof children === 'function' ? children(fieldId, helpId) : children;
  return (
    <div className={`am-field ${layout === 'stack' ? 'am-field--stack' : ''} ${className}`}>
      <div className='am-field__text'>
        <label htmlFor={fieldId} className='am-field__label'>
          {label}
        </label>
        {help && (
          <div id={helpId} className='am-field__help'>
            {help}
          </div>
        )}
        {error && (
          <div id={help ? undefined : helpId} className='am-field__error' role='alert'>
            {error}
          </div>
        )}
      </div>
      <div className='am-field__control'>{control}</div>
    </div>
  );
}

/**
 * Text / number input (plan 3): glass-soft fill, radius 12, height 44, no border, a 1.5 px `faint`
 * baseline 12 px in from each side (honey 2 px on focus, with the honey ring around the field),
 * cream text 17 px (never under 16, so iOS never zooms). An optional latte unit sits inside.
 *
 * @param {object} props
 * @param {string} [props.unit] e.g. "min", "s", "%"
 * @param {string|number} [props.width] CSS width of the field box, e.g. 184 or '100%'
 * @param {boolean} [props.invalid] coral baseline and aria-invalid
 * @param {string} [props.className] classes for the field box
 * All other props go to the <input>.
 */
export function Input({ unit, width, invalid, className = '', style, ...rest }) {
  // The unit is drawn inside the box; screen readers get it as the field's description.
  const unitId = `unit-${useId()}`;
  const describedBy = unit
    ? [rest['aria-describedby'], unitId].filter(Boolean).join(' ')
    : rest['aria-describedby'];
  return (
    <span
      className={`am-box ${className}`}
      style={{ width: typeof width === 'number' ? `${width}px` : width, ...style }}
      data-invalid={invalid ? 'true' : undefined}
    >
      <input
        className='am-box__input'
        aria-invalid={invalid ? 'true' : undefined}
        {...rest}
        aria-describedby={describedBy}
      />
      {unit && (
        <span id={unitId} className='am-box__unit' aria-hidden='true'>
          {unit}
        </span>
      )}
    </span>
  );
}

/**
 * Native select in the same field box, with a latte chevron.
 *
 * @param {object} props
 * @param {{value: string|number, label: string, disabled?: boolean}[]} [props.options]
 *   or pass <option> children
 * @param {string|number} [props.width]
 */
export function Select({ options, width, invalid, className = '', style, children, ...rest }) {
  return (
    <span
      className={`am-box am-box--select ${className}`}
      style={{ width: typeof width === 'number' ? `${width}px` : width, ...style }}
      data-invalid={invalid ? 'true' : undefined}
    >
      <select className='am-box__input' aria-invalid={invalid ? 'true' : undefined} {...rest}>
        {options
          ? options.map(o => (
              <option key={o.value} value={o.value} disabled={o.disabled}>
                {o.label}
              </option>
            ))
          : children}
      </select>
      <Glyph name='chevronDown' size={20} className='am-box__chevron' />
    </span>
  );
}

/** Multi-line glass-soft field: notes, descriptions. Radius 12, 17 px text. */
export function TextArea({ className = '', rows = 3, ...rest }) {
  return <textarea rows={rows} className={`am-textarea ${className}`} {...rest} />;
}

/**
 * Switch (plan 3): 46 x 28; off = `hair` track with a cream 60 % thumb, on = cream track with a
 * deep thumb. A button with role="switch".
 *
 * @param {object} props
 * @param {boolean} props.checked
 * @param {(checked: boolean) => void} props.onChange
 * @param {string} [props.id]
 * @param {boolean} [props.disabled]
 * @param {string} [props.ariaLabel] when there is no Field label pointing at it
 * @param {string} [props.name] when set, a hidden input carries "true"/"false" for form posts
 */
export function Toggle({ checked, onChange, id, disabled, ariaLabel, name, className = '' }) {
  return (
    <>
      <button
        type='button'
        role='switch'
        id={id}
        aria-checked={checked ? 'true' : 'false'}
        aria-label={ariaLabel}
        disabled={disabled}
        className={`am-switch ${className}`}
        onClick={() => onChange?.(!checked)}
      />
      {name && <input type='hidden' name={name} value={checked ? 'true' : 'false'} />}
    </>
  );
}

const clamp = (v, min, max) =>
  Math.min(max ?? Infinity, Math.max(min ?? -Infinity, Math.round(v * 1e6) / 1e6));

/**
 * − and + as bare GlyphButtons around a Fraunces figure (plan 3). Either controlled with
 * `onChange(next)` (value +/- step, clamped) or wired to commands with `onDecrement` /
 * `onIncrement` (e.g. the firmware's raise / lower requests).
 *
 * @param {object} props
 * @param {number|null} props.value
 * @param {string} [props.unit]
 * @param {number} [props.step=1]
 * @param {number} [props.min]
 * @param {number} [props.max]
 * @param {number} [props.decimals=0]
 * @param {(next: number) => void} [props.onChange]
 * @param {() => void} [props.onDecrement]
 * @param {() => void} [props.onIncrement]
 * @param {string} props.decrementLabel translated, e.g. t`Lower the target`
 * @param {string} props.incrementLabel
 * @param {number} [props.size=28] figure size
 * @param {number} [props.minWidth=92] figure cell width, so the circles never move
 * @param {boolean} [props.disabled]
 */
export function Stepper({
  value,
  unit,
  step = 1,
  min,
  max,
  decimals = 0,
  onChange,
  onDecrement,
  onIncrement,
  decrementLabel,
  incrementLabel,
  size = 28,
  minWidth = 92,
  disabled = false,
  className = '',
}) {
  const v = Number.isFinite(value) ? value : null;
  const atMin = v !== null && min != null && v <= min;
  const atMax = v !== null && max != null && v >= max;
  const dec = () => (onDecrement ? onDecrement() : onChange?.(clamp((v ?? 0) - step, min, max)));
  const inc = () => (onIncrement ? onIncrement() : onChange?.(clamp((v ?? 0) + step, min, max)));
  return (
    <div className={`am-stepper ${className}`}>
      <GlyphButton
        glyph='minus'
        size={22}
        label={decrementLabel}
        disabled={disabled || atMin}
        onClick={dec}
      />
      <Numeral
        value={v === null ? null : formatFigure(v, decimals)}
        unit={unit}
        size={size}
        className='am-stepper__figure'
        style={{ minWidth: `${minWidth}px` }}
      />
      <GlyphButton
        glyph='plus'
        size={22}
        label={incrementLabel}
        disabled={disabled || atMax}
        onClick={inc}
      />
    </div>
  );
}
