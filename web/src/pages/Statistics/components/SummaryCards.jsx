import { useLingui } from '@lingui/react/macro';
import { FigureRow } from '../../ShotHistory/FigureRow.jsx';

// Presentational only: the totals from StatisticsService.summary as a centred row of figures with
// latte words under them (plan 7.3), never tiles.

// Seconds below a minute, then m:ss, then h:mm (clock figures keep the full precision).
function splitDuration(seconds) {
  if (!Number.isFinite(seconds) || seconds <= 0) return { value: 0, unit: 's' };
  const total = Math.round(seconds);
  const pad = n => String(n).padStart(2, '0');
  if (total >= 3600) {
    return {
      value: `${Math.floor(total / 3600)}:${pad(Math.floor((total % 3600) / 60))}`,
      unit: 'h',
    };
  }
  if (total >= 60) return { value: `${Math.floor(total / 60)}:${pad(total % 60)}`, unit: 'min' };
  return { value: total, unit: 's' };
}

function splitMass(value, small, large) {
  const numeric = Number(value);
  if (!Number.isFinite(numeric)) return { value: null, unit: small };
  if (Math.abs(numeric) >= 1000) return { value: numeric / 1000, decimals: 2, unit: large };
  return { value: numeric, decimals: 1, unit: small };
}

export function SummaryCards({ summary }) {
  const { t } = useLingui();
  if (!summary) return null;

  const items = [
    {
      label: t`Total Shots`,
      value: Number.isFinite(summary.totalShots) ? summary.totalShots : null,
    },
    { label: t`Total Weight`, ...splitMass(summary.totalWeight, 'g', 'kg') },
    { label: t`Total Pumped Water`, ...splitMass(summary.totalWater, 'ml', 'l') },
    { label: t`Total Duration`, ...splitDuration(summary.totalDuration) },
  ];

  return <FigureRow items={items} size={40} className='gap-x-14' />;
}
