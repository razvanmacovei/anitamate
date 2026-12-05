import { useId, useState } from 'preact/hooks';
import { Input, Toggle } from '../Field.jsx';
import { Numeral } from '../Numeral.jsx';
import './settings.css';

/**
 * Building blocks shared by the Settings tabs and the setup wizard (plan 7.5, 7.6), in the v3
 * language: cream words on the rust ground, a Fraunces section name centred on the column, a short
 * latte sentence under it, then the rows from `Field`. No cards, no boxes; one `hair` line between
 * sections and none between rows.
 */

/**
 * One settings section: the Fraunces `section` name centred, an optional switch beside it
 * (plugins), an optional latte sentence under it, then the rows. Sections after the first get a
 * 1 px `hair` line with 40 px (48 desktop) of air on both sides, so a stack of sections needs no wrapper styling
 * beyond `SectionStack`.
 *
 * @param {object} props
 * @param {preact.ComponentChildren} props.title
 * @param {{checked: boolean, onChange: (v: boolean) => void, disabled?: boolean, ariaLabel: string}} [props.toggle]
 * @param {preact.ComponentChildren} [props.help]
 * @param {string} [props.className]
 */
export function Section({ title, toggle, help, className = '', children }) {
  const id = `st-${useId()}`;
  return (
    <section
      aria-labelledby={id}
      className={`st-section border-hair not-first:desk:pt-12 not-first:border-t not-first:pt-10 ${className}`}
    >
      <div className='flex min-h-11 flex-wrap items-center justify-center gap-x-5 gap-y-2'>
        <h2 id={id} className='font-display text-section text-cream m-0 text-center text-balance'>
          {title}
        </h2>
        {toggle && (
          <Toggle
            checked={!!toggle.checked}
            onChange={toggle.onChange}
            disabled={toggle.disabled}
            ariaLabel={toggle.ariaLabel}
          />
        )}
      </div>
      {help && <Note className='mx-auto mt-2 text-center text-balance'>{help}</Note>}
      {children && <div className='st-body mt-4'>{children}</div>}
    </section>
  );
}

/** A column of `Section`s: 40 px (48 desktop) between them, the hairline drawn by each section. */
export function SectionStack({ className = '', children }) {
  return <div className={`desk:gap-12 flex flex-col gap-10 ${className}`}>{children}</div>;
}

/** A quiet latte sentence (Nunito 400, 16 px). */
export function Note({ className = '', children, ...rest }) {
  return (
    <p className={`text-small text-latte m-0 max-w-[60ch] ${className}`} {...rest}>
      {children}
    </p>
  );
}

/** A latte caption for small facts next to or under a row ("Saved", "Up to date"). */
export function Caption({ className = '', children, ...rest }) {
  return (
    <p className={`text-small text-latte m-0 ${className}`} {...rest}>
      {children}
    </p>
  );
}

/**
 * A row of bare words (TextLinks) and at most one Capsule, centred on the column by default.
 *
 * @param {object} props
 * @param {'center'|'start'|'end'} [props.align='center']
 * @param {string} [props.className]
 */
export function Links({ align = 'center', className = '', children }) {
  const justify =
    align === 'start' ? 'justify-start' : align === 'end' ? 'justify-end' : 'justify-center';
  return (
    <div className={`flex flex-wrap items-center gap-x-7 gap-y-3 ${justify} ${className}`}>
      {children}
    </div>
  );
}

/**
 * Show / hide password input in the glass-soft field box, with a quiet latte word to reveal it.
 */
export function PasswordInput({ shown, onToggle, showLabel, hideLabel, width = 240, ...rest }) {
  return (
    <span className='inline-flex max-w-full items-center gap-4'>
      <span className='am-box' style={{ width: typeof width === 'number' ? `${width}px` : width }}>
        <input
          className='am-box__input'
          type={shown ? 'text' : 'password'}
          autoComplete='off'
          {...rest}
        />
      </span>
      <button
        type='button'
        className='am-link'
        aria-pressed={shown ? 'true' : 'false'}
        onClick={onToggle}
      >
        {shown ? hideLabel : showLabel}
      </button>
    </span>
  );
}

/**
 * An Input that keeps what is being typed as a local draft and hands it over on commit (change
 * event: blur or Enter). For values the form converts (numbers, scaled units), so a half-typed
 * "0." is never turned into 0 under the cursor.
 *
 * @param {object} props
 * @param {string|number} props.value committed value
 * @param {(text: string) => void} props.onCommit
 */
export function DraftInput({ value, onCommit, ...rest }) {
  const [draft, setDraft] = useState(null);
  return (
    <Input
      {...rest}
      value={draft ?? value ?? ''}
      onInput={e => setDraft(e.currentTarget.value)}
      onChange={e => {
        setDraft(null);
        onCommit(e.currentTarget.value);
      }}
    />
  );
}

/**
 * A native range in cream with its value as a Fraunces figure on the right (LED brightness).
 *
 * @param {object} props
 * @param {number} props.value
 * @param {(value: number) => void} props.onInput
 * @param {number|string} [props.figure] shown figure, defaults to value
 * @param {string} [props.unit]
 */
export function Range({ value, onInput, figure, unit, min = 0, max = 100, step = 1, ...rest }) {
  return (
    <span className='inline-flex items-center gap-4'>
      <input
        type='range'
        className='accent-cream h-11 w-[180px] max-w-[50vw] cursor-pointer disabled:cursor-default disabled:opacity-50'
        min={min}
        max={max}
        step={step}
        value={value}
        onInput={e => onInput(Number(e.currentTarget.value))}
        {...rest}
      />
      <Numeral
        value={figure ?? value}
        unit={unit}
        className='text-figure-sm text-cream inline-block w-[64px] text-right'
      />
    </span>
  );
}
