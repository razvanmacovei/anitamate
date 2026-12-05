import { useLingui } from '@lingui/react/macro';
import { Glyph } from '../Glyph.jsx';
import { TextLink } from '../Controls.jsx';

const formatWeight = w => (Number.isFinite(w) ? w.toFixed(1) : '0.0');

/**
 * Right side of the header (spec 5.2). Desktop: scale glyph, sage "connected" dot, "Precisa,
 * 31.2 g" (or a "No scale" link to Settings > Scales) and "Tank 70%" with a level sensor.
 * Phone (`compact`): the live weight and the tank level (or "Tank low"). While the WebSocket is
 * down both read "Reconnecting".
 *
 * @param {object} props
 * @param {ReturnType<import('./useHeaderStatus.js').useHeaderStatus>} props.status
 * @param {boolean} [props.compact]
 */
export function HeaderStatus({ status, compact = false }) {
  const { t } = useLingui();
  const { connected, scale, tank } = status;

  if (!connected) {
    return (
      <div className='am-status' role='status'>
        <span>{t`Reconnecting`}</span>
      </div>
    );
  }

  const weight = scale ? formatWeight(scale.weight) : null;
  const percent = tank?.percent;
  const tankText = percent != null ? t`Tank ${percent}%` : tank?.low ? t`Tank low` : null;

  if (compact) {
    return (
      <div className='am-status'>
        {scale && (
          <span className='am-status__item'>
            <Glyph name='scale' size={22} strokeWidth={1.6} className='am-status__glyph' />
            <span className='tabular-nums'>{t`${weight} g`}</span>
          </span>
        )}
        {tankText && <span className='tabular-nums'>{tankText}</span>}
      </div>
    );
  }

  const name = scale?.name || (scale?.hardware ? t`Scale` : null);
  return (
    <div className='am-status'>
      {scale ? (
        <span className='am-status__item'>
          <Glyph name='scale' size={22} strokeWidth={1.6} className='am-status__glyph' />
          <span className='am-status__dot' role='img' aria-label={t`Scale connected`} />
          <span className='tabular-nums'>{name ? t`${name}, ${weight} g` : t`${weight} g`}</span>
        </span>
      ) : (
        <TextLink href='/settings/bluetooth' className='am-status__link'>
          {t`No scale`}
        </TextLink>
      )}
      {tankText && <span className='tabular-nums'>{tankText}</span>}
    </div>
  );
}
