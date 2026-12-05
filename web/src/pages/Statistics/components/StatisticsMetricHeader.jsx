import { FontAwesomeIcon } from '@fortawesome/react-fontawesome';
import { Numeral } from '../../../ui/Numeral.jsx';
import { STATISTICS_DENSE_VALUE_CLASS, STATISTICS_METRIC_LABEL_CLASS } from './statisticsUi';

export function StatisticsMetricHeader({
  accentColor,
  icon,
  label,
  unit = null,
  value,
  valueClassName = 'font-display text-cream text-[26px] leading-none',
}) {
  return (
    <div className='flex items-center gap-2.5'>
      <div
        className='flex h-10 w-10 shrink-0 items-center justify-center sm:h-11 sm:w-11'
        style={{
          color: accentColor,
        }}
      >
        <FontAwesomeIcon icon={icon} className='text-lg' />
      </div>

      <div className='min-w-0 flex-1'>
        {/* One Numeral, so the unit sits on the figures' baseline (a separate flex item with
            overflow hidden aligned to its box instead). */}
        <div className={`truncate ${valueClassName} ${STATISTICS_DENSE_VALUE_CLASS}`}>
          <Numeral value={value} unit={unit || undefined} unitSize={14} />
        </div>
        <div className={`mt-1 truncate ${STATISTICS_METRIC_LABEL_CLASS}`}>{label}</div>
      </div>
    </div>
  );
}
