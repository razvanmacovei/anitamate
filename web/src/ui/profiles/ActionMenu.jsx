import { useMemo } from 'preact/hooks';
import { Sheet } from '../Dialog.jsx';
import { Popover } from '../Popover.jsx';
import { useIsPhone } from '../useMediaQuery.js';

/**
 * The actions behind a "more" glyph (plan 7.2): a deep popover next to the glyph on wider screens,
 * a bottom sheet on phones. Items are bare words, one per line; destructive ones in coral. No
 * icons, no boxes. An item with `href` is a link; a `note` is a latte line that does nothing.
 *
 * @param {object} props
 * @param {boolean} props.open
 * @param {() => void} props.onClose
 * @param {{current: HTMLElement|null}} props.anchor the glyph that opens it (aria-expanded), or an
 *   element around it: the menu then anchors to (and gives focus back to) the button inside
 * @param {preact.ComponentChildren} [props.title] the sheet's headline (phones), e.g. the name
 * @param {string} props.ariaLabel
 * @param {{key: string, label: preact.ComponentChildren, onClick?: () => void, href?: string,
 *   tone?: 'danger', disabled?: boolean, title?: string, pressed?: boolean, ariaLabel?: string,
 *   note?: boolean}[]} props.items
 */
export function ActionMenu({ open, onClose, anchor, title, ariaLabel, items }) {
  const phone = useIsPhone();
  const target = useMemo(
    () => ({
      get current() {
        const el = anchor?.current;
        if (!el || el.matches?.('button, a')) return el ?? null;
        return el.querySelector?.('button, a') ?? el;
      },
    }),
    [anchor],
  );
  const list = (
    <ul className='pf-menu' role='list'>
      {items.map(item => (
        <li key={item.key}>
          {item.note ? (
            <span className='pf-menu__note'>{item.label}</span>
          ) : item.href && !item.disabled ? (
            <a
              href={item.href}
              className='pf-menu__item'
              aria-label={item.ariaLabel}
              onClick={onClose}
            >
              {item.label}
            </a>
          ) : (
            <button
              type='button'
              className={`pf-menu__item ${item.tone === 'danger' ? 'pf-menu__item--danger' : ''}`}
              disabled={item.disabled}
              title={item.title}
              aria-label={item.ariaLabel}
              aria-pressed={item.pressed == null ? undefined : item.pressed ? 'true' : 'false'}
              onClick={() => {
                onClose();
                item.onClick?.();
              }}
            >
              {item.label}
            </button>
          )}
        </li>
      ))}
    </ul>
  );
  if (phone) {
    return (
      <Sheet open={open} onClose={onClose} title={title} ariaLabel={ariaLabel}>
        {list}
      </Sheet>
    );
  }
  return (
    <Popover
      open={open}
      onClose={onClose}
      anchor={target}
      placement='bottom-end'
      ariaLabel={ariaLabel}
    >
      {list}
    </Popover>
  );
}
