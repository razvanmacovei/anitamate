import { useEffect, useRef, useState } from 'preact/hooks';
import Chart from '../../../utils/lineChart.js';
import { FontAwesomeIcon } from '@fortawesome/react-fontawesome';
import { faChevronDown } from '@fortawesome/free-solid-svg-icons/faChevronDown';
import {
  aggregateTrendsByGranularity,
  formatTrendBucketTickLabel,
  formatTrendBucketTooltipTitle,
} from '../utils/trendBuckets';
import { getAnalyzerSurfaceTriggerClasses } from '../../ShotAnalyzer/components/analyzerControlStyles';
import { CardTitle } from '../../../components/CardTitle';
import { COLORS, FONTS } from '../../../ui/tokens.js';
import { msg } from '@lingui/core/macro';
import { Trans, useLingui } from '@lingui/react/macro';

// Chart-level trend aggregation stays local to this component so users can switch
// metric and bucket size without rerunning StatisticsService.
const TREND_METRICS = [
  {
    key: 'duration',
    label: msg`Duration (s)`,
    colorVar: '--statistics-trend-duration',
    color: COLORS.cream,
  },
  {
    key: 'weight',
    label: msg`Weight (g)`,
    colorVar: '--analyzer-weight-text',
    color: COLORS.honey,
  },
  {
    key: 'water',
    label: msg`Pumped Water (ml)`,
    colorVar: '--statistics-trend-water',
    color: COLORS.latte,
  },
  {
    key: 'shotCount',
    label: msg`Shots`,
    colorVar: '--statistics-trend-shots-brown',
    color: COLORS.honey,
  },
  {
    key: 'avgPressure',
    label: msg`Avg Pressure (bar)`,
    colorVar: '--analyzer-pressure-text',
    color: COLORS.cream,
  },
  {
    key: 'avgFlow',
    label: msg`Avg Pump Flow (ml/s)`,
    colorVar: '--analyzer-flow-text',
    color: COLORS.latte,
  },
  {
    key: 'avgTemp',
    label: msg`Avg Temp (℃)`,
    colorVar: '--analyzer-temp-text',
    color: COLORS.latte,
  },
  {
    key: 'avgPuckFlow',
    label: msg`Avg Puck Flow (ml/s)`,
    colorVar: '--analyzer-puckflow-text',
    color: COLORS.sage,
  },
];

const GRANULARITY_OPTIONS = [
  { value: 'day', label: msg({ message: 'Day', context: 'time bucket' }) },
  { value: 'week', label: msg({ message: 'Week', context: 'time bucket' }) },
  { value: 'month', label: msg({ message: 'Month', context: 'time bucket' }) },
  { value: 'year', label: msg({ message: 'Year', context: 'time bucket' }) },
];

function getGranularityLabel(granularity) {
  return (
    GRANULARITY_OPTIONS.find(option => option.value === granularity)?.label ||
    GRANULARITY_OPTIONS[2].label
  );
}

function getAdaptiveMaxTicks(containerWidth) {
  if (!Number.isFinite(containerWidth) || containerWidth <= 0) return 8;
  if (containerWidth < 360) return 4;
  if (containerWidth < 520) return 6;
  if (containerWidth < 760) return 8;
  return 10;
}

function resolveCssColorVar(colorVar, fallback) {
  if (!colorVar || globalThis.window === undefined) return fallback;
  try {
    const value = globalThis.window
      .getComputedStyle(globalThis.document.documentElement)
      .getPropertyValue(colorVar)
      .trim();
    return value || fallback;
  } catch {
    return fallback;
  }
}

function resolveMetricColor(metricDef) {
  return resolveCssColorVar(metricDef?.colorVar, metricDef?.color || COLORS.latte);
}

function withAlpha(color, alphaHex) {
  if (typeof color !== 'string') return color;
  const trimmed = color.trim();
  if (/^#[0-9a-fA-F]{6}$/.test(trimmed)) return `${trimmed}${alphaHex}`;
  if (/^#[0-9a-fA-F]{3}$/.test(trimmed)) {
    const [, r, g, b] = trimmed;
    return `#${r}${r}${g}${g}${b}${b}${alphaHex}`;
  }
  return trimmed;
}

function formatTrendMetricValue(value, metricKey) {
  const numericValue = Number(value);
  if (!Number.isFinite(numericValue)) return '';
  return metricKey === 'shotCount' ? String(Math.round(numericValue)) : numericValue.toFixed(1);
}

function formatUniqueTrendMetricTick(value, index, ticks, metricKey) {
  const label = formatTrendMetricValue(value, metricKey);
  if (!label || index === 0 || !Array.isArray(ticks)) return label;

  const previousLabel = formatTrendMetricValue(ticks[index - 1]?.value, metricKey);
  return label === previousLabel ? '' : label;
}

// v3 chart type (plan 3, RecorderChart): Nunito 400, 13 px axes, deep tooltips.
const CHART_FONT_FAMILY = FONTS.sans;
const CHART_TICK_FONT = { family: CHART_FONT_FAMILY, size: 13, weight: '400' };
const CHART_TOOLTIP_TITLE_FONT = { family: CHART_FONT_FAMILY, size: 14, weight: '400' };
const CHART_TOOLTIP_BODY_FONT = { family: CHART_FONT_FAMILY, size: 13, weight: '400' };

export function TrendChart({ trends }) {
  const { t, i18n } = useLingui();
  const containerRef = useRef(null);
  const canvasRef = useRef(null);
  const chartInstance = useRef(null);
  const [selectedMetric, setSelectedMetric] = useState('shotCount');
  const [selectedGranularity, setSelectedGranularity] = useState('day');
  const [containerWidth, setContainerWidth] = useState(0);

  useEffect(() => {
    const element = containerRef.current;
    if (!element) return;

    const updateWidth = () => {
      const nextWidth = element.getBoundingClientRect().width;
      setContainerWidth(prev => (Math.abs(prev - nextWidth) < 1 ? prev : nextWidth));
    };

    updateWidth();

    // Only the tick density adapts to width; the selected bucket size remains user-controlled.
    if (typeof ResizeObserver === 'undefined') {
      globalThis.window?.addEventListener('resize', updateWidth);
      return () => globalThis.window?.removeEventListener('resize', updateWidth);
    }

    const observer = new ResizeObserver(() => updateWidth());
    observer.observe(element);
    return () => observer.disconnect();
  }, []);

  useEffect(() => {
    if (chartInstance.current) {
      chartInstance.current.destroy();
      chartInstance.current = null;
    }

    if (!trends || trends.length === 0 || !canvasRef.current) return;

    const metricDef = TREND_METRICS.find(m => m.key === selectedMetric) || TREND_METRICS[0];
    const metricColor = resolveMetricColor(metricDef);
    const tickColor = resolveCssColorVar('--statistics-trend-axis-tick', COLORS.latte);
    const gridColor = resolveCssColorVar('--statistics-trend-grid', 'transparent');
    const tooltipBg = resolveCssColorVar('--statistics-trend-tooltip-bg', COLORS.deep);
    const granularityLabel = i18n._(getGranularityLabel(selectedGranularity));
    const metricLabel =
      metricDef.key === 'shotCount' ? t`Shots / ${granularityLabel}` : i18n._(metricDef.label);
    const data = aggregateTrendsByGranularity(trends, metricDef.key, selectedGranularity);
    const maxTicksLimit = getAdaptiveMaxTicks(containerWidth);

    try {
      chartInstance.current = new Chart(canvasRef.current, {
        type: 'line',
        data: {
          datasets: [
            {
              label: metricLabel,
              data,
              borderColor: metricColor,
              // The area fades from 28% under the line to nothing on the baseline (v3 curve area).
              backgroundColor: context => {
                const area = context.chart?.chartArea;
                if (!area) return withAlpha(metricColor, '1F');
                const gradient = context.chart.ctx.createLinearGradient(
                  0,
                  area.top,
                  0,
                  area.bottom,
                );
                gradient.addColorStop(0, withAlpha(metricColor, '47'));
                gradient.addColorStop(1, withAlpha(metricColor, '00'));
                return gradient;
              },
              fill: true,
              pointRadius: 2.5,
              pointHoverRadius: 5,
              pointBackgroundColor: metricColor,
              pointBorderWidth: 0,
              borderWidth: 2,
              borderCapStyle: 'round',
              borderJoinStyle: 'round',
              tension: 0,
            },
          ],
        },
        options: {
          responsive: true,
          maintainAspectRatio: false,
          animation: false,
          interaction: { mode: 'index', intersect: false },
          plugins: {
            legend: { display: false },
            tooltip: {
              backgroundColor: tooltipBg,
              titleColor: COLORS.cream,
              bodyColor: COLORS.latte,
              borderWidth: 0,
              cornerRadius: 12,
              padding: 12,
              displayColors: false,
              titleFont: CHART_TOOLTIP_TITLE_FONT,
              bodyFont: CHART_TOOLTIP_BODY_FONT,
              callbacks: {
                title: ctx => {
                  const raw = ctx[0]?.raw;
                  return formatTrendBucketTooltipTitle(raw, selectedGranularity);
                },
                label: ctx =>
                  `${metricLabel}: ${formatTrendMetricValue(ctx.parsed.y, metricDef.key)}`,
                afterBody: ctx => {
                  if (metricDef.key === 'shotCount') return [];
                  const raw = ctx?.[0]?.raw;
                  if (!raw || !Number.isFinite(raw.shotCount)) return [];
                  const shotCount = raw.shotCount;
                  return [t`Shots: ${shotCount}`];
                },
              },
            },
          },
          scales: {
            x: {
              type: 'linear',
              ticks: {
                font: CHART_TICK_FONT,
                color: tickColor,
                callback: value =>
                  formatTrendBucketTickLabel(Number(value), selectedGranularity, {
                    containerWidth,
                  }),
                maxTicksLimit,
              },
              grid: { color: gridColor, drawTicks: false },
              border: { display: true, color: COLORS.line, width: 1 },
            },
            y: {
              min: metricDef.key === 'shotCount' ? 0 : undefined,
              ticks: {
                font: CHART_TICK_FONT,
                color: tickColor,
                callback: (value, index, ticks) =>
                  formatUniqueTrendMetricTick(value, index, ticks, metricDef.key),
              },
              grid: { color: gridColor, drawTicks: false },
              border: { display: false },
            },
          },
        },
      });
    } catch {
      // Chart creation can fail transiently during rapid metric/granularity switches.
    }

    return () => {
      if (chartInstance.current) {
        chartInstance.current.destroy();
        chartInstance.current = null;
      }
    };
  }, [trends, selectedMetric, selectedGranularity, containerWidth, t, i18n]);

  if (!trends || trends.length === 0) return null;

  return (
    <div>
      <div className='mb-4 flex flex-col items-center gap-2'>
        <CardTitle>
          <Trans>Trend Chart</Trans>
        </CardTitle>
        <div className='flex items-center justify-center gap-3'>
          <div className={`relative flex h-10 min-h-0 shrink-0 items-center`}>
            <select
              className={getAnalyzerSurfaceTriggerClasses({
                className: `h-10 min-h-0 w-[8.75rem] max-w-[8.75rem] appearance-none rounded-md border-0 bg-transparent px-2.5 pr-6 text-[15px] font-normal shadow-none outline-none`,
              })}
              value={selectedMetric}
              onChange={e => setSelectedMetric(e.target.value)}
              aria-label={t`Trend metric`}
              title={t`Trend metric`}
            >
              {TREND_METRICS.map(m => (
                <option key={m.key} value={m.key}>
                  {i18n._(m.label)}
                </option>
              ))}
            </select>
            <span className='text-latte pointer-events-none absolute top-1/2 right-2 -translate-y-1/2 text-[13px]'>
              <FontAwesomeIcon icon={faChevronDown} />
            </span>
          </div>
          <div className={`relative flex h-10 min-h-0 shrink-0 items-center`}>
            <select
              className={getAnalyzerSurfaceTriggerClasses({
                className: `h-10 min-h-0 w-[5rem] max-w-[5rem] appearance-none rounded-md border-0 bg-transparent px-2.5 pr-6 text-[15px] font-normal shadow-none outline-none`,
              })}
              value={selectedGranularity}
              onChange={e => setSelectedGranularity(e.target.value)}
              aria-label={t`Trend bucket size`}
              title={t`Trend bucket size`}
            >
              {GRANULARITY_OPTIONS.map(option => (
                <option key={option.value} value={option.value}>
                  {i18n._(option.label)}
                </option>
              ))}
            </select>
            <span className='text-latte pointer-events-none absolute top-1/2 right-2 -translate-y-1/2 text-[13px]'>
              <FontAwesomeIcon icon={faChevronDown} />
            </span>
          </div>
        </div>
      </div>
      <div ref={containerRef} className='relative h-56 w-full'>
        <canvas ref={canvasRef} />
      </div>
    </div>
  );
}
