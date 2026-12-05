import { useLingui } from '@lingui/react/macro';
import { Glyph } from '../Glyph.jsx';

const formatWeight = w => (Number.isFinite(w) ? w.toFixed(1) : '0.0');

function Item({ glyph, state = 'on', label, href, slashed = false }) {
  const cls = `am-status__item am-status__item--${state}`;
  const icon = <Glyph name={glyph} size={18} strokeWidth={1.5} slashed={slashed} />;
  if (href) {
    return (
      <a href={href} className={cls} aria-label={label} title={label}>
        {icon}
      </a>
    );
  }
  return (
    <span className={cls} role='img' aria-label={label} title={label}>
      {icon}
    </span>
  );
}

/**
 * The status row (plan 6, spec v3.9): what the panel shows at its top, as bare 18 px hairline
 * glyphs, no words. Each glyph has an accessible name and a tooltip.
 * - link: faint when connected, honey pulsing while reconnecting, latte with a slash after 10 s
 * - scale (bt glyph, a link to Settings > Scales): faint when connected, honey pulsing while
 *   scanning, latte with a slash when there is none
 * - tank (only with a level sensor or tank switch): faint, honey when low
 * - update (only when one is available): honey, a link to Settings > System
 *
 * @param {object} props
 * @param {ReturnType<import('./useHeaderStatus.js').useHeaderStatus>} props.status
 */
export function HeaderStatus({ status }) {
  const { t } = useLingui();
  const { link, scale, scanning, tank, update } = status;

  const linkLabel =
    link === 'on' ? t`Connected` : link === 'busy' ? t`Reconnecting` : t`Not connected`;

  let scaleItem;
  if (scale) {
    const weight = formatWeight(scale.weight);
    const name = scale.name || (scale.hardware ? t`Scale` : null);
    scaleItem = {
      state: 'on',
      label: name ? t`${name}, ${weight} g` : t`${weight} g`,
      slashed: false,
    };
  } else if (scanning) {
    scaleItem = { state: 'busy', label: t`Looking for the scale`, slashed: false };
  } else {
    scaleItem = { state: 'off', label: t`No scale`, slashed: true };
  }

  const tankLabel =
    tank?.percent != null ? t`Tank ${tank.percent}%` : tank?.low ? t`Tank low` : null;

  return (
    <div className='am-status' role='group' aria-label={t`Status`}>
      <span className='sr-only' role='status'>
        {link === 'on' ? '' : linkLabel}
      </span>
      <Item glyph='wifi' state={link} label={linkLabel} slashed={link === 'off'} />
      <Item
        glyph='bt'
        state={scaleItem.state}
        label={scaleItem.label}
        slashed={scaleItem.slashed}
        href='/settings/bluetooth'
      />
      {tankLabel && <Item glyph='water' state={tank.low ? 'warn' : 'on'} label={tankLabel} />}
      {update && (
        <Item glyph='update' state='warn' label={t`Update available`} href='/settings/system' />
      )}
    </div>
  );
}
