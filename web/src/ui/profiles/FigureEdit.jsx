import { useEffect, useRef, useState } from 'preact/hooks';
import { useLingui } from '@lingui/react/macro';
import { GlyphButton } from '../Controls.jsx';
import { Numeral, formatFigure } from '../Numeral.jsx';
import { roundTo } from './profileModel.js';

const clamp = (v, min, max) => Math.min(max ?? Infinity, Math.max(min ?? -Infinity, v));

function parse(text) {
  const n = Number.parseFloat(String(text).replace(',', '.').trim());
  return Number.isFinite(n) ? n : null;
}

/**
 * A Fraunces figure the user can type into: shows a Numeral (fixed digit cells) and becomes a
 * small input on click or Enter. Arrow up / down step the value while the figure has focus.
 */
function TypeableFigure({
  value,
  unit,
  unitLeft,
  decimals,
  step,
  min,
  max,
  onChange,
  label,
  size,
  minWidth,
  autoEdit = false,
  onDone,
  disabled,
  id,
  className = '',
}) {
  const [editing, setEditing] = useState(autoEdit);
  const [draft, setDraft] = useState('');
  const input = useRef(null);
  const shown = Number.isFinite(value) ? formatFigure(value, decimals) : '';

  useEffect(() => {
    if (!editing) return;
    setDraft(shown);
    requestAnimationFrame(() => {
      input.current?.focus();
      input.current?.select();
    });
    // Only when editing starts.
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, [editing]);

  const commit = () => {
    const n = parse(draft);
    if (n !== null) onChange(roundTo(clamp(n, min, max), step));
    setEditing(false);
  };

  const stepBy = dir => onChange(roundTo(clamp((value || 0) + dir * step, min, max), step));

  const style = { fontSize: `${size}px`, minWidth: minWidth ? `${minWidth}px` : undefined };

  if (editing) {
    return (
      <span className={`pf-figure pf-figure--editing ${className}`} style={style}>
        {unitLeft && <span className='pf-figure__unit-left'>{unitLeft}</span>}
        <input
          ref={input}
          id={id}
          className='pf-figure__input'
          inputMode='decimal'
          enterKeyHint='done'
          aria-label={label}
          value={draft}
          style={{ width: `${Math.max(1.6, draft.length * 0.6 + 0.3)}em` }}
          onInput={e => setDraft(e.currentTarget.value)}
          onBlur={() => {
            commit();
            onDone?.('blur');
          }}
          onKeyDown={e => {
            if (e.key === 'Enter') {
              e.preventDefault();
              commit();
              onDone?.('enter');
            } else if (e.key === 'Escape') {
              e.preventDefault();
              e.stopPropagation();
              setEditing(false);
              onDone?.('escape');
            }
          }}
        />
        {unit && <span className='pf-figure__unit'>{unit}</span>}
      </span>
    );
  }

  return (
    <button
      type='button'
      id={id}
      className={`pf-figure ${className}`}
      style={style}
      disabled={disabled}
      aria-label={`${label}: ${shown || '-'}${unit ? ` ${unit}` : ''}`}
      onClick={() => setEditing(true)}
      onKeyDown={e => {
        if (e.key === 'ArrowUp' || e.key === 'ArrowRight') {
          e.preventDefault();
          stepBy(1);
        } else if (e.key === 'ArrowDown' || e.key === 'ArrowLeft') {
          e.preventDefault();
          stepBy(-1);
        }
      }}
    >
      {unitLeft && <span className='pf-figure__unit-left'>{unitLeft}</span>}
      <Numeral value={Number.isFinite(value) ? shown : null} unit={unit} />
    </button>
  );
}

/**
 * Stepper with a typeable figure (plan 3: bare − and + glyphs around a Fraunces 28 figure, a glass
 * disc behind a glyph only while it is pressed). Tap the figure to type an exact value.
 *
 * @param {object} props
 * @param {number|null} props.value
 * @param {string} [props.unit]
 * @param {string} [props.unitLeft] unit printed before the figure ("1:")
 * @param {number} [props.step=1]
 * @param {number} [props.min]
 * @param {number} [props.max]
 * @param {number} [props.decimals=0]
 * @param {(next: number) => void} props.onChange
 * @param {string} props.label accessible name of the value
 * @param {number} [props.size=28]
 * @param {number} [props.minWidth=84]
 * @param {number} [props.circle=22] glyph size of − and +
 */
export function FigureStepper({
  value,
  unit,
  unitLeft,
  step = 1,
  min,
  max,
  decimals = 0,
  onChange,
  label,
  size = 28,
  minWidth = 64,
  circle = 22,
  disabled = false,
  autoEdit = false,
  onDone,
  id,
  className = '',
}) {
  const { t } = useLingui();
  const v = Number.isFinite(value) ? value : null;
  return (
    <span className={`am-stepper pf-stepper ${className}`}>
      <GlyphButton
        glyph='minus'
        size={circle}
        label={t`Lower ${label}`}
        disabled={disabled || (v !== null && min != null && v <= min)}
        onClick={() => onChange(roundTo(clamp((v ?? 0) - step, min, max), step))}
      />
      <TypeableFigure
        value={v}
        unit={unit}
        unitLeft={unitLeft}
        decimals={decimals}
        step={step}
        min={min}
        max={max}
        onChange={onChange}
        label={label}
        size={size}
        minWidth={minWidth}
        autoEdit={autoEdit}
        onDone={onDone}
        disabled={disabled}
        id={id}
      />
      <GlyphButton
        glyph='plus'
        size={circle}
        label={t`Raise ${label}`}
        disabled={disabled || (v !== null && max != null && v >= max)}
        onClick={() => onChange(roundTo(clamp((v ?? 0) + step, min, max), step))}
      />
    </span>
  );
}

/**
 * A figure inside a running sentence (the recipe sentence, plan 7.2): Fraunces cream with a 1 px
 * dashed `line` underline that means "editable". Clicking it turns it into a stepper in place;
 * it folds back when focus leaves, on Enter or on Escape.
 */
export function InlineFigure({
  value,
  unit,
  step = 1,
  min,
  max,
  decimals = 0,
  onChange,
  label,
  size = 30,
  emptyText,
  start,
}) {
  const [open, setOpen] = useState(false);
  const group = useRef(null);
  const trigger = useRef(null);
  const v = Number.isFinite(value) ? value : null;

  const close = reason => {
    setOpen(false);
    if (reason !== 'blur') requestAnimationFrame(() => trigger.current?.focus());
  };

  if (open) {
    return (
      <span
        ref={group}
        className='pf-inline--open'
        onFocusOut={e => {
          if (!group.current?.contains(e.relatedTarget)) setOpen(false);
        }}
        onKeyDown={e => {
          if (e.key === 'Escape') {
            e.preventDefault();
            close('escape');
          }
        }}
      >
        <FigureStepper
          value={v ?? start ?? min ?? 0}
          unit={unit}
          step={step}
          min={min}
          max={max}
          decimals={decimals}
          onChange={onChange}
          label={label}
          size={size}
          minWidth={0}
          circle={20}
          autoEdit
          onDone={reason => {
            if (reason !== 'blur') close(reason);
          }}
        />
      </span>
    );
  }
  return (
    <button
      ref={trigger}
      type='button'
      className='pf-inline'
      style={{ fontSize: `${size}px` }}
      aria-label={`${label}: ${v === null ? emptyText || '-' : formatFigure(v, decimals)}${unit && v !== null ? ` ${unit}` : ''}`}
      onClick={() => setOpen(true)}
    >
      {v === null && emptyText ? (
        <span className='pf-inline__empty'>{emptyText}</span>
      ) : (
        <Numeral value={v === null ? null : formatFigure(v, decimals)} unit={unit} />
      )}
    </button>
  );
}
