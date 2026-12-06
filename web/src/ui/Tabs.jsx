import { useLayoutEffect, useRef, useState } from 'preact/hooks';

const DOT = 4;

/**
 * Words with a cream dot under the selected one (plan 3, the prototype's Adjust row): nav, mode
 * words, sub-views (History, Analyzer, Statistics) and choices. Selected = cream, the others latte
 * (never dimmed cream). No boxes, no segmented controls. The dot slides with transform (220 ms
 * ease-in-out) and jumps under reduced motion. Rows are centred and wrap by default.
 *
 * Semantics follow `variant`:
 * - 'nav': <nav> of links (items need `href`), `aria-current="page"` on the active one
 * - 'tabs': role=tablist / tab, arrow keys move the selection (or only the focus with
 *   `activation='manual'`, for words that act on the machine: Enter or Space then selects)
 * - 'choice': role=radiogroup / radio, arrow keys move the selection (settings and editors)
 *
 * @param {object} props
 * @param {{value: string|number, label: preact.ComponentChildren, href?: string,
 *   disabled?: boolean, ariaLabel?: string, after?: preact.ComponentChildren}[]} props.items
 * @param {string|number|null} props.value selected item's value (null = none, no dot)
 * @param {(value: any) => void} [props.onChange]
 * @param {'nav'|'tabs'|'choice'} [props.variant='tabs']
 * @param {string} [props.ariaLabel]
 * @param {boolean} [props.centered=true] centre the row (and wrap it); false = start-aligned
 * @param {number} [props.indexOffset=-6] dot top relative to the bottom of the word's box; the
 *   default puts it about 10 px under the baseline
 * @param {string} [props.className] layout of the row, e.g. 'gap-8'
 * @param {string} [props.itemClassName] e.g. 'text-[15px]'
 * @param {'auto'|'manual'} [props.activation='auto'] manual: arrow keys move focus only
 */
export function Tabs({
  items,
  value,
  onChange,
  variant = 'tabs',
  ariaLabel,
  centered = true,
  indexOffset = -6,
  className = '',
  itemClassName = '',
  activation = 'auto',
}) {
  const root = useRef(null);
  const [pos, setPos] = useState(null);
  const placed = useRef(false);

  useLayoutEffect(() => {
    const el = root.current;
    if (!el) return undefined;
    const measure = () => {
      const active = el.querySelector('[data-active="true"]');
      if (!active) {
        setPos(null);
        return;
      }
      setPos({
        x: Math.round(active.offsetLeft + active.offsetWidth / 2 - DOT / 2),
        y: Math.round(active.offsetTop + active.offsetHeight + indexOffset),
      });
    };
    measure();
    const ro = typeof ResizeObserver !== 'undefined' ? new ResizeObserver(measure) : null;
    ro?.observe(el);
    const active = el.querySelector('[data-active="true"]');
    if (active) ro?.observe(active);
    document.fonts?.ready.then(measure).catch(() => {});
    return () => ro?.disconnect();
  }, [value, items.length, indexOffset]);

  // The first placement must not slide in from the corner.
  const animate = placed.current;
  if (pos) placed.current = true;

  const role = variant === 'tabs' ? 'tab' : variant === 'choice' ? 'radio' : undefined;
  const enabled = items.filter(item => !item.disabled);

  const onKeyDown = event => {
    if (variant === 'nav' || !onChange) return;
    const step = { ArrowRight: 1, ArrowDown: 1, ArrowLeft: -1, ArrowUp: -1 }[event.key];
    if (!step) return;
    event.preventDefault();
    const find = v => root.current?.querySelector(`[data-value="${CSS.escape(String(v))}"]`);
    if (activation === 'manual') {
      const focused = enabled.findIndex(item => find(item.value) === document.activeElement);
      const from = focused >= 0 ? focused : enabled.findIndex(item => item.value === value);
      const next = enabled[(from + step + enabled.length) % enabled.length];
      if (next) find(next.value)?.focus();
      return;
    }
    const at = enabled.findIndex(item => item.value === value);
    const next = enabled[(at + step + enabled.length) % enabled.length];
    if (!next) return;
    onChange(next.value);
    requestAnimationFrame(() => find(next.value)?.focus());
  };

  const children = items.map(item => {
    const active = item.value === value;
    const common = {
      className: `am-tab ${itemClassName}`,
      'data-active': active ? 'true' : 'false',
      'data-value': String(item.value),
      'aria-label': item.ariaLabel,
    };
    if (variant === 'nav') {
      return (
        <a
          key={String(item.value)}
          href={item.href}
          aria-current={active ? 'page' : undefined}
          {...common}
        >
          {item.label}
          {item.after}
        </a>
      );
    }
    return (
      <button
        key={String(item.value)}
        type='button'
        role={role}
        aria-selected={variant === 'tabs' ? active : undefined}
        aria-checked={variant === 'choice' ? active : undefined}
        tabIndex={active || (value == null && item === enabled[0]) ? 0 : -1}
        disabled={item.disabled}
        onClick={() => onChange?.(item.value)}
        {...common}
      >
        {item.label}
        {item.after}
      </button>
    );
  });

  const index = (
    <span
      aria-hidden='true'
      className='am-tabs__index'
      style={{
        opacity: pos ? 1 : 0,
        transform: pos ? `translate(${pos.x}px, ${pos.y}px)` : undefined,
        transition: animate ? undefined : 'none',
      }}
    />
  );

  if (variant === 'nav') {
    return (
      <nav
        ref={root}
        aria-label={ariaLabel}
        className={`am-tabs ${centered ? 'am-tabs--centered' : ''} ${className}`}
      >
        {children}
        {index}
      </nav>
    );
  }
  return (
    <div
      ref={root}
      role={variant === 'tabs' ? 'tablist' : 'radiogroup'}
      aria-label={ariaLabel}
      className={`am-tabs ${centered ? 'am-tabs--centered' : ''} ${className}`}
      onKeyDown={onKeyDown}
    >
      {children}
      {index}
    </div>
  );
}

/** Settings-style choice between a few words: Tabs with radio semantics. */
export function Choice(props) {
  return <Tabs variant='choice' {...props} />;
}
