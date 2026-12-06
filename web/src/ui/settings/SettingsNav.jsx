import { Tabs } from '../Tabs.jsx';

/**
 * The settings tab words (plan 7.5): one centred row under the shell header, latte words, the
 * current one cream with the dot. It wraps to two centred lines of three on phones instead of scrolling
 * sideways.
 *
 * @param {object} props
 * @param {{value: string, label: string, href: string}[]} props.items
 * @param {string} props.value
 * @param {string} props.ariaLabel
 */
export function SettingsTabs({ items, value, ariaLabel }) {
  return (
    <Tabs
      variant='nav'
      ariaLabel={ariaLabel}
      items={items}
      value={value}
      className='mx-auto max-w-[300px] gap-x-7 gap-y-1 sm:max-w-none'
      itemClassName='whitespace-nowrap'
    />
  );
}
