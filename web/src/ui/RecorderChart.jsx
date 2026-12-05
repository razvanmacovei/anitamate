import { useEffect, useRef } from 'preact/hooks';
import { Trans, useLingui } from '@lingui/react/macro';
import { Chart, LineController, LineElement, LinearScale, PointElement, Tooltip } from 'chart.js';
import { COLORS, FONTS, SERIES } from './tokens.js';
import { applyChartTheme } from './chartTheme.js';

Chart.register(LineController, LineElement, LinearScale, PointElement, Tooltip);
applyChartTheme(Chart);

// Room outside the plot for the axes (ticks, numbers, unit names, time labels).
const PAD = { full: { l: 40, r: 40, t: 24, b: 30 }, compact: { l: 32, r: 34, t: 22, b: 28 } };
const AXIS_FONT = `600 12px ${FONTS.sans}`;

function xGrid(xMax, compact) {
  const label = xMax <= 40 ? 10 : xMax <= 90 ? 20 : 30;
  const minor = compact ? label / 2 : label <= 10 ? 1 : label / 5;
  const major = compact ? minor : label / 2;
  return { label, minor, major };
}

function line(ctx, x1, y1, x2, y2, color, width) {
  ctx.strokeStyle = color;
  ctx.lineWidth = width;
  ctx.beginPath();
  ctx.moveTo(x1, y1);
  ctx.lineTo(x2, y2);
  ctx.stroke();
}

// Draws the recorder furniture: time ruler, ticked pressure axis (left, roast) and weight axis
// (right, ink), unit names, phase marks and names, and the live "now" line with its end point.
const recorderPlugin = {
  id: 'amRecorder',
  beforeDatasetsDraw(chart, _args, opts) {
    const { ctx, chartArea: a, scales } = chart;
    if (!a || !opts) return;
    const compact = opts.compact;
    const xs = scales.x;
    const xMax = xs.max;
    const g = xGrid(xMax, compact);
    ctx.save();
    ctx.font = AXIS_FONT;
    ctx.lineCap = 'butt';

    // Time ruler
    line(ctx, a.left, a.bottom, a.right, a.bottom, COLORS.grad, 1.5);
    ctx.fillStyle = COLORS.roast;
    ctx.textAlign = 'center';
    ctx.textBaseline = 'alphabetic';
    for (let s = 0; s <= xMax + 1e-6; s += g.minor) {
      const x = xs.getPixelForValue(s);
      const isMajor = Math.abs(s / g.major - Math.round(s / g.major)) < 1e-6;
      line(
        ctx,
        x,
        a.bottom,
        x,
        a.bottom + (isMajor ? 8 : 4),
        isMajor ? COLORS.scale : COLORS.grad,
        isMajor ? 1.5 : 1,
      );
      if (Math.abs(s / g.label - Math.round(s / g.label)) < 1e-6) {
        const last = s + g.label > xMax + 1e-6;
        ctx.fillText(last ? `${Math.round(s)} s` : `${Math.round(s)}`, x, a.bottom + 24);
      }
    }

    // Pressure axis, left
    if (opts.left) {
      const ys = scales.p;
      const top = ys.max;
      const minor = compact ? 3 : 1;
      const major = compact ? 6 : 3;
      ctx.textAlign = 'right';
      for (let b = 0; b <= top + 1e-6; b += minor) {
        const y = ys.getPixelForValue(b);
        const isMajor = b % major === 0;
        line(
          ctx,
          a.left - (isMajor ? 8 : 4),
          y,
          a.left,
          y,
          isMajor ? COLORS.scale : COLORS.grad,
          isMajor ? 1.5 : 1,
        );
        if (isMajor && b) ctx.fillText(String(b), a.left - 13, y + 4);
      }
      ctx.fillText(opts.leftUnit, a.left - 8, a.top - 10);
    }

    // Weight axis, right
    if (opts.right) {
      const ws = scales.w;
      const top = ws.max;
      const label = compact ? top / 2 : top / 4;
      const minor = label / 2;
      ctx.textAlign = 'left';
      ctx.fillStyle = COLORS.ink;
      for (let w = 0; w <= top + 1e-6; w += minor) {
        const y = ws.getPixelForValue(w);
        const isMajor = Math.abs(w / label - Math.round(w / label)) < 1e-6;
        line(
          ctx,
          a.right,
          y,
          a.right + (isMajor ? 8 : 4),
          y,
          isMajor ? COLORS.scale : COLORS.grad,
          isMajor ? 1.5 : 1,
        );
        if (isMajor && w) ctx.fillText(String(Math.round(w)), a.right + 13, y + 4);
      }
      ctx.fillText(opts.rightUnit, a.right + 13, a.top - 10);
    }

    // Phase boundaries on the baseline, names between them (full size only)
    const phases = opts.phases || [];
    ctx.fillStyle = COLORS.roast;
    ctx.textAlign = 'center';
    phases.forEach((phase, i) => {
      const x = xs.getPixelForValue(phase.t);
      if (phase.t > 0 && phase.t < xMax) line(ctx, x, a.bottom - 10, x, a.bottom, COLORS.ink, 1.5);
      if (compact || !phase.name) return;
      const end = Math.min(phases[i + 1]?.t ?? opts.lastT ?? xMax, xMax);
      const x2 = xs.getPixelForValue(end);
      if (x2 - x < ctx.measureText(phase.name).width + 12) return;
      ctx.fillText(phase.name, (x + x2) / 2, a.bottom - 16);
    });

    // Live "now" hairline
    if (opts.live && Number.isFinite(opts.lastT)) {
      const x = xs.getPixelForValue(opts.lastT);
      line(ctx, x, a.top, x, a.bottom, COLORS.grad, 1);
    }
    ctx.restore();
  },
  afterDatasetsDraw(chart, _args, opts) {
    if (!opts?.live || !opts.endPoint) return;
    const { ctx, scales } = chart;
    const { t, v, axis } = opts.endPoint;
    const x = scales.x.getPixelForValue(t);
    const y = scales[axis].getPixelForValue(v);
    ctx.save();
    ctx.fillStyle = COLORS.paper;
    ctx.strokeStyle = COLORS.ink;
    ctx.lineWidth = 2;
    ctx.beginPath();
    ctx.arc(x, y, 4, 0, Math.PI * 2);
    ctx.fill();
    ctx.stroke();
    ctx.restore();
  },
};

const DEFAULT_SHOW = { pressure: true, weight: true, temperature: true, flow: false };

function series(samples, key) {
  const out = [];
  for (const s of samples) {
    const v = s[key];
    if (Number.isFinite(v) && Number.isFinite(s.t)) out.push({ x: s.t, y: v });
  }
  return out;
}

/**
 * Shot recorder chart (spec 5.1, 5.3, 5.5): a time ruler at the bottom, ticked pressure axis on
 * the left (bar, roast), ticked weight axis on the right (g, ink), phase marks and names on the
 * baseline, temperature as a thin caramel trace (80 to 100 °C), flow as a 2 px scale trace on the
 * left axis (hidden by default). No frame, no grid, no animation. Chart.js underneath.
 *
 * @param {object} props
 * @param {{t: number, pressure?: number, weight?: number, flow?: number,
 *   temperature?: number}[]} props.samples time in seconds from the shot start
 * @param {{t: number, name?: string}[]} [props.phases] phase starts (seconds) and names
 * @param {{t: number, pressure?: number, weight?: number}[]} [props.ghost] previous shot, dashed
 * @param {{pressure?: boolean, weight?: boolean, temperature?: boolean, flow?: boolean}} [props.show]
 * @param {number} [props.duration=30] minimum time span; grows to fit the samples
 * @param {number} [props.weightMax] top of the weight axis; default fits the data (min 40)
 * @param {[number, number]} [props.temperatureRange=[80, 100]]
 * @param {boolean} [props.live] draws the "now" hairline and the end point
 * @param {'full'|'compact'} [props.size='full'] compact = phone and history rows
 * @param {number} [props.height] plot height in px; default 240 full, 96 compact
 * @param {string} [props.ariaLabel] summary for screen readers, e.g. the summary sentence
 * @param {string} [props.className]
 */
export function RecorderChart({
  samples = [],
  phases = [],
  ghost,
  show = DEFAULT_SHOW,
  duration = 30,
  weightMax,
  temperatureRange = [80, 100],
  live = false,
  size = 'full',
  height,
  ariaLabel,
  className = '',
}) {
  const { t } = useLingui();
  const canvas = useRef(null);
  const chartRef = useRef(null);
  const compact = size === 'compact';
  const pad = PAD[compact ? 'compact' : 'full'];
  const plotHeight = height ?? (compact ? 96 : 240);
  const visible = { ...DEFAULT_SHOW, ...show };

  const lastT = samples.length ? samples[samples.length - 1].t : null;
  const xMax = Math.max(duration, Math.ceil(((lastT ?? 0) + 0.5) / 5) * 5);
  const maxWeight = samples.reduce(
    (m, s) => (Number.isFinite(s.weight) ? Math.max(m, s.weight) : m),
    0,
  );
  // Multiples of 20 keep the labels round: 40 -> 10/20/30/40, 60 -> 15/30/45/60.
  const wTop = weightMax ?? Math.max(40, Math.ceil((maxWeight * 1.05) / 20) * 20);
  const pTop = 12;

  const datasets = [];
  const add = (key, axis, color, width, extra = {}) =>
    datasets.push({
      label: key,
      data: series(samples, key),
      yAxisID: axis,
      borderColor: color,
      borderWidth: width,
      pointRadius: 0,
      pointHoverRadius: 0,
      tension: 0,
      parsing: false,
      normalized: true,
      ...extra,
    });
  if (ghost?.length) {
    datasets.push({
      label: 'ghost-pressure',
      data: series(ghost, 'pressure'),
      yAxisID: 'p',
      borderColor: SERIES.ghost,
      borderWidth: 1.5,
      borderDash: [4, 4],
      pointRadius: 0,
      parsing: false,
    });
  }
  if (visible.temperature) add('temperature', 'tc', SERIES.temperature, 1.5);
  if (visible.flow) add('flow', 'p', SERIES.flow, 2);
  if (visible.weight) add('weight', 'w', SERIES.weight, 2);
  if (visible.pressure) add('pressure', 'p', SERIES.pressure, 2);

  const last = samples[samples.length - 1];
  const endPoint =
    live && last
      ? visible.weight && Number.isFinite(last.weight)
        ? { t: last.t, v: last.weight, axis: 'w' }
        : visible.pressure && Number.isFinite(last.pressure)
          ? { t: last.t, v: last.pressure, axis: 'p' }
          : null
      : null;

  const names = {
    pressure: t`Pressure`,
    weight: t`Weight`,
    flow: t`Flow`,
    temperature: t`Temperature`,
  };
  const units = { pressure: 'bar', weight: 'g', flow: 'g/s', temperature: '°C' };

  const options = {
    responsive: true,
    maintainAspectRatio: false,
    animation: false,
    normalized: true,
    events: ['mousemove', 'mouseout', 'touchstart', 'touchmove'],
    layout: { padding: { left: pad.l, right: pad.r, top: pad.t, bottom: pad.b } },
    interaction: { mode: 'nearest', axis: 'x', intersect: false },
    scales: {
      x: { type: 'linear', min: 0, max: xMax, display: false },
      p: { type: 'linear', min: 0, max: pTop, display: false },
      w: { type: 'linear', min: 0, max: wTop, display: false },
      tc: {
        type: 'linear',
        min: temperatureRange[0],
        max: temperatureRange[1],
        display: false,
      },
    },
    plugins: {
      legend: { display: false },
      tooltip: {
        enabled: true,
        filter: item => !String(item.dataset.label).startsWith('ghost'),
        callbacks: {
          title: items => (items.length ? `${items[0].parsed.x.toFixed(1)} s` : ''),
          label: item =>
            `${names[item.dataset.label] ?? item.dataset.label} ${item.parsed.y.toFixed(1)} ${units[item.dataset.label] ?? ''}`,
        },
      },
      amRecorder: {
        compact,
        left: visible.pressure || visible.flow,
        right: visible.weight,
        leftUnit: 'bar',
        rightUnit: 'g',
        phases,
        live,
        lastT,
        endPoint,
      },
    },
  };

  useEffect(() => {
    if (!canvas.current) return undefined;
    const chart = new Chart(canvas.current, {
      type: 'line',
      data: { datasets },
      options,
      plugins: [recorderPlugin],
    });
    chartRef.current = chart;
    // Canvas text needs the web font; redraw once it is in.
    document.fonts?.ready.then(() => chartRef.current?.update('none')).catch(() => {});
    return () => {
      chart.destroy();
      chartRef.current = null;
    };
    // Created once; the effect below pushes every later data and option change into it.
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, []);

  useEffect(() => {
    const chart = chartRef.current;
    if (!chart) return;
    chart.data.datasets = datasets;
    chart.options = options;
    chart.update('none');
  });

  return (
    <div
      className={`am-chart ${className}`}
      style={{ height: `${plotHeight + pad.t + pad.b}px` }}
      role='img'
      aria-label={ariaLabel ?? t`Shot chart`}
    >
      <canvas ref={canvas} />
    </div>
  );
}

function LegendWord({ k, on, onToggle, children }) {
  if (!onToggle) {
    return (
      <span className={`am-legend__word am-legend__word--${k}`} data-off={on ? undefined : 'true'}>
        {children}
      </span>
    );
  }
  return (
    <button
      type='button'
      className={`am-legend__word am-legend__word--${k}`}
      aria-pressed={on ? 'true' : 'false'}
      onClick={() => onToggle(k)}
    >
      {children}
    </button>
  );
}

/**
 * The legend written as a sentence (spec 5.1): "Pressure in bar, left. Weight in grams, right.
 * Temperature, 80 to 100 °C." The coloured words toggle their series (aria-pressed).
 *
 * @param {object} props
 * @param {{pressure?: boolean, weight?: boolean, temperature?: boolean, flow?: boolean}} props.show
 * @param {(key: 'pressure'|'weight'|'temperature'|'flow') => void} [props.onToggle]
 * @param {boolean} [props.flow] include the flow sentence
 * @param {[number, number]} [props.temperatureRange=[80, 100]]
 * @param {string} [props.className]
 */
export function RecorderLegend({
  show = DEFAULT_SHOW,
  onToggle,
  flow = false,
  temperatureRange = [80, 100],
  className = '',
}) {
  const visible = { ...DEFAULT_SHOW, ...show };
  const [lo, hi] = temperatureRange;
  return (
    <p className={`am-legend ${className}`}>
      <Trans>
        <LegendWord k='pressure' on={visible.pressure} onToggle={onToggle}>
          Pressure
        </LegendWord>{' '}
        in bar, left.
      </Trans>{' '}
      <Trans>
        <LegendWord k='weight' on={visible.weight} onToggle={onToggle}>
          Weight
        </LegendWord>{' '}
        in grams, right.
      </Trans>{' '}
      <Trans>
        <LegendWord k='temperature' on={visible.temperature} onToggle={onToggle}>
          Temperature
        </LegendWord>
        , {lo} to {hi} °C.
      </Trans>
      {flow && (
        <>
          {' '}
          <Trans>
            <LegendWord k='flow' on={visible.flow} onToggle={onToggle}>
              Flow
            </LegendWord>{' '}
            in millilitres per second, left.
          </Trans>
        </>
      )}
    </p>
  );
}
