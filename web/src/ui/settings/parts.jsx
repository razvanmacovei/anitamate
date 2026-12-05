import { useId, useState } from 'preact/hooks';
import { Input, Toggle } from '../Field.jsx';
import { Numeral } from '../Numeral.jsx';

/**
 * Building blocks shared by the Settings tabs and the setup wizard (spec 5.6, 5.7). Plain type on
 * paper: an h3 per section, rows from `Field`, quiet roast sentences. No cards, no dividers.
 */

/**
 * One settings section: Fraunces 21 title, an optional switch on the title row (plugins), an
 * optional roast sentence under it, then the rows.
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
    <section aria-labelledby={id} className={`st-section ${className}`}>
      <div className={`flex items-center justify-between gap-6 ${toggle ? 'min-h-11' : ''}`}>
        <h3 id={id} className='text-h3 text-ink m-0'>
          {title}
        </h3>
        {toggle && (
          <Toggle
            checked={!!toggle.checked}
            onChange={toggle.onChange}
            disabled={toggle.disabled}
            ariaLabel={toggle.ariaLabel}
          />
        )}
      </div>
      {help && <Note className='mt-1'>{help}</Note>}
      {children && <div className='mt-1'>{children}</div>}
    </section>
  );
}

/** A quiet roast sentence (Nunito 500 15). */
export function Note({ className = '', children, ...rest }) {
  return (
    <p
      className={`text-roast m-0 max-w-[60ch] text-[15px] leading-[1.5] font-medium ${className}`}
      {...rest}
    >
      {children}
    </p>
  );
}

/** A Nunito 600 caption for small facts under a row ("Last done 12 May"). */
export function Caption({ className = '', children, ...rest }) {
  return (
    <p className={`text-caption text-roast m-0 ${className}`} {...rest}>
      {children}
    </p>
  );
}

/** A row of text links with the spec's 22 px gap. */
export function Links({ className = '', children }) {
  return (
    <div className={`flex flex-wrap items-center gap-x-[22px] gap-y-3 ${className}`}>
      {children}
    </div>
  );
}

/**
 * The tab's own h1 (desktop shows the tab name; phones show "Settings" with the word row).
 */
export function TabTitle({ children }) {
  return (
    <h1 className='text-h1-sm desk:text-h1 text-ink desk:block m-0 mb-6 hidden'>{children}</h1>
  );
}

/**
 * Show / hide password input wrapped in the well field box, with a quiet text toggle.
 */
export function PasswordInput({ shown, onToggle, showLabel, hideLabel, width = 240, ...rest }) {
  return (
    <span className='inline-flex items-center gap-4'>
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
 * A native range in ink with its value as a figure on the right (LED brightness).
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
        className='accent-ink h-11 w-[180px] max-w-[50vw] cursor-pointer disabled:cursor-default disabled:opacity-50'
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
        className='text-figure-sm text-ink inline-block w-[64px] text-right'
      />
    </span>
  );
}
