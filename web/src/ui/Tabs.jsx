import { useLayoutEffect, useRef, useState } from 'preact/hooks';

/**
 * Words with a rust index under the selected one (spec 5.1, 5.2): nav, mode words (Brew, Steam,
 * Water, Flush), sub-views (History, Analyzer, Statistics) and choices (Pressure / Flow,
 * Progress / Chart). Selected = ink, others roast. No boxes, no segmented controls.
 * The index slides with transform (220 ms ease-in-out) and jumps under reduced motion.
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
 * @param {string|number|null} props.value selected item's value (null = none, no index)
 * @param {(value: any) => void} [props.onChange]
 * @param {'nav'|'tabs'|'choice'} [props.variant='tabs']
 * @param {string} [props.ariaLabel]
 * @param {number} [props.indexWidth=16] nav 18, mode words 16, choices 16 to 18
 * @param {number} [props.indexOffset=-2] offset of the index from the word's box; the default puts it
 *   12 px under the text, as in the mockups
 * @param {string} [props.className] layout of the row, e.g. 'gap-8' or 'justify-between'
 * @param {string} [props.itemClassName] e.g. 'text-[15px]' for the phone bottom nav
 * @param {'auto'|'manual'} [props.activation='auto'] manual: arrow keys move focus only
 */
export function Tabs({
  items,
  value,
  onChange,
  variant = 'tabs',
  ariaLabel,
  indexWidth = 16,
  indexOffset = -2,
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
        x: Math.round(active.offsetLeft + active.offsetWidth / 2 - indexWidth / 2),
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
  }, [value, items.length, indexWidth, indexOffset]);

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
        width: `${indexWidth}px`,
        opacity: pos ? 1 : 0,
        transform: pos ? `translate(${pos.x}px, ${pos.y}px)` : undefined,
        transition: animate ? undefined : 'none',
      }}
    />
  );

  if (variant === 'nav') {
    return (
      <nav ref={root} aria-label={ariaLabel} className={`am-tabs ${className}`}>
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
      className={`am-tabs ${className}`}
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
