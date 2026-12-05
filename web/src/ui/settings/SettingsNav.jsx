import { useEffect, useRef } from 'preact/hooks';
import { Tabs } from '../Tabs.jsx';

const PITCH = 48;

/**
 * Desktop settings index (spec 5.6), drawn like the panel menu: a 2 px grad line, a 10 px scale
 * tick per tab, the tab word in Fraunces 21 roast; the current tab in Fraunces 26 ink with a
 * 22 px rust index across the line. The index slides (220 ms) and jumps under reduced motion.
 *
 * @param {object} props
 * @param {{value: string, label: string, href: string}[]} props.items
 * @param {string} props.value
 * @param {string} props.ariaLabel
 */
export function SettingsIndex({ items, value, ariaLabel }) {
  const at = items.findIndex(item => item.value === value);
  return (
    <nav aria-label={ariaLabel}>
      <ul className='relative m-0 list-none p-0'>
        <span
          aria-hidden='true'
          className='bg-grad absolute left-[32px] w-[2px]'
          style={{ top: `${PITCH / 2}px`, bottom: `${PITCH / 2 - 1}px` }}
        />
        {items.map(item => {
          const active = item.value === value;
          return (
            <li key={item.value} className='relative'>
              <span
                aria-hidden='true'
                className='bg-scale absolute left-[33px] h-[2px] w-[10px]'
                style={{ top: `${PITCH / 2 - 1}px` }}
              />
              <a
                href={item.href}
                aria-current={active ? 'page' : undefined}
                className={`font-display flex items-center pl-[58px] no-underline transition-colors duration-(--am-dur-hover) ease-out ${
                  active ? 'text-ink text-[26px]' : 'text-roast hover:text-ink text-[21px]'
                }`}
                style={{ height: `${PITCH}px` }}
              >
                {item.label}
              </a>
            </li>
          );
        })}
        {at >= 0 && (
          <span
            aria-hidden='true'
            className='bg-rust absolute top-0 left-[22px] h-[3px] w-[22px] rounded-full transition-transform duration-(--am-dur-index) ease-in-out'
            style={{ transform: `translateY(${at * PITCH + PITCH / 2 - 1.5}px)` }}
          />
        )}
      </ul>
    </nav>
  );
}

/**
 * Phone: the tab words as a horizontally scrolling row under the title (spec 5.6). The current
 * word scrolls into view.
 */
export function SettingsWordRow({ items, value, ariaLabel }) {
  const scroller = useRef(null);
  useEffect(() => {
    const el = scroller.current?.querySelector('[data-active="true"]');
    el?.scrollIntoView?.({ block: 'nearest', inline: 'center' });
  }, [value]);
  return (
    <div
      ref={scroller}
      className='-mx-gutter px-gutter [scrollbar-width:none] overflow-x-auto [&::-webkit-scrollbar]:hidden'
    >
      <Tabs
        variant='nav'
        ariaLabel={ariaLabel}
        items={items}
        value={value}
        className='w-max gap-7 pb-1'
        itemClassName='whitespace-nowrap'
      />
    </div>
  );
}
