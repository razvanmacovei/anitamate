import { useEffect, useRef } from 'preact/hooks';
import { useLingui } from '@lingui/react/macro';
import { Chart, LineController, LineElement, LinearScale, PointElement, Tooltip } from 'chart.js';
import { COLORS, FONTS, SERIES, SERIES_STROKE } from './tokens.js';
import { applyChartTheme } from './chartTheme.js';

Chart.register(LineController, LineElement, LinearScale, PointElement, Tooltip);
applyChartTheme(Chart);

// Room outside the plot for the axes (ticks, numbers, unit names, time labels).
const PAD = { full: { l: 40, r: 40, t: 24, b: 30 }, compact: { l: 32, r: 34, t: 22, b: 28 } };
const AXIS_FONT = `400 13px ${FONTS.sans}`;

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

// Draws the recorder furniture: the time baseline with its ticks, the pressure axis (left, cream)
// and the weight axis (right, honey), unit names, phase marks and names, the sage time window, the
// target weight line, and the live "now" line with its end point. No grid, no frame.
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

    // Time baseline
    line(ctx, a.left, a.bottom, a.right, a.bottom, COLORS.line, 1);
    ctx.fillStyle = COLORS.latte;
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
        isMajor ? COLORS.line : COLORS.hair,
        1,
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
      ctx.fillStyle = COLORS.cream;
      for (let b = 0; b <= top + 1e-6; b += minor) {
        const y = ys.getPixelForValue(b);
        const isMajor = b % major === 0;
        line(ctx, a.left - (isMajor ? 8 : 4), y, a.left, y, isMajor ? COLORS.line : COLORS.hair, 1);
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
      ctx.fillStyle = COLORS.honey;
      for (let w = 0; w <= top + 1e-6; w += minor) {
        const y = ws.getPixelForValue(w);
        const isMajor = Math.abs(w / label - Math.round(w / label)) < 1e-6;
        line(
          ctx,
          a.right,
          y,
          a.right + (isMajor ? 8 : 4),
          y,
          isMajor ? COLORS.line : COLORS.hair,
          1,
        );
        if (isMajor && w) ctx.fillText(String(Math.round(w)), a.right + 13, y + 4);
      }
      ctx.fillText(opts.rightUnit, a.right + 13, a.top - 10);
    }

    // Phase boundaries on the baseline, names between them (full size only)
    const phases = opts.phases || [];
    ctx.fillStyle = COLORS.latte;
    ctx.textAlign = 'center';
    phases.forEach((phase, i) => {
      const x = xs.getPixelForValue(phase.t);
      if (phase.t > 0 && phase.t < xMax) line(ctx, x, a.top, x, a.bottom, COLORS.hair, 1);
      if (compact || !phase.name) return;
      const end = Math.min(phases[i + 1]?.t ?? opts.lastT ?? xMax, xMax);
      const x2 = xs.getPixelForValue(end);
      if (x2 - x < ctx.measureText(phase.name).width + 12) return;
      ctx.fillText(phase.name, (x + x2) / 2, a.bottom - 16);
    });

    // The profile's time window: a sage bar on the baseline
    if (Array.isArray(opts.window) && opts.window.length === 2) {
      const [t0, t1] = opts.window;
      const x0 = xs.getPixelForValue(Math.max(0, t0));
      const x1 = xs.getPixelForValue(Math.min(xMax, t1));
      if (x1 > x0) {
        ctx.lineCap = 'round';
        line(ctx, x0, a.bottom, x1, a.bottom, SERIES.window, SERIES_STROKE.window.width);
        ctx.lineCap = 'butt';
      }
    }

    // Target weight: a dashed honey line across the plot
    if (opts.right && Number.isFinite(opts.targetWeight)) {
      const y = scales.w.getPixelForValue(opts.targetWeight);
      ctx.setLineDash(SERIES_STROKE.target.dash);
      line(ctx, a.left, y, a.right, y, SERIES.target, SERIES_STROKE.target.width);
      ctx.setLineDash([]);
    }

    // Live "now" hairline
    if (opts.live && Number.isFinite(opts.lastT)) {
      const x = xs.getPixelForValue(opts.lastT);
      line(ctx, x, a.top, x, a.bottom, COLORS.hair, 1);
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
    ctx.fillStyle = COLORS.ground;
    ctx.strokeStyle = axis === 'w' ? SERIES.weight : SERIES.pressure;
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
 * Shot recorder chart (plan 3, the prototype's chart()): one meaning per colour. Pressure cream
 * 2 px (left axis, bar), weight honey 2 px (right axis, g), flow cream 45 % 1.4 px (left axis,
 * hidden by default), temperature latte 70 % dashed 1.2 px (80 to 100 °C), the previous shot dashed.
 * A 1 px `line` baseline with quiet ticks, `hair` phase boundaries with latte names on the baseline,
 * an optional sage time window and dashed honey target weight. No frame, no grid, no animation.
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
 * @param {[number, number]} [props.window] the profile's time window in seconds (sage bar)
 * @param {number} [props.targetWeight] grams, dashed honey line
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
  window: timeWindow,
  targetWeight,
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
      borderWidth: SERIES_STROKE.ghost.width,
      borderDash: SERIES_STROKE.ghost.dash,
      pointRadius: 0,
      parsing: false,
    });
  }
  if (visible.temperature)
    add('temperature', 'tc', SERIES.temperature, SERIES_STROKE.temperature.width, {
      borderDash: SERIES_STROKE.temperature.dash,
    });
  if (visible.flow) add('flow', 'p', SERIES.flow, SERIES_STROKE.flow.width);
  if (visible.weight) add('weight', 'w', SERIES.weight, SERIES_STROKE.weight.width);
  if (visible.pressure) add('pressure', 'p', SERIES.pressure, SERIES_STROKE.pressure.width);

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
      // Explicit axes: a scale no dataset uses (a series switched off) otherwise throws in
      // Chart.js determineAxis ("Cannot determine type of 'tc' axis").
      x: { type: 'linear', axis: 'x', min: 0, max: xMax, display: false },
      p: { type: 'linear', axis: 'y', min: 0, max: pTop, display: false },
      w: { type: 'linear', axis: 'y', min: 0, max: wTop, display: false },
      tc: {
        type: 'linear',
        axis: 'y',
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
        window: timeWindow,
        targetWeight,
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

function LegendWord({ k, on, onToggle, title, children }) {
  if (!onToggle) {
    return (
      <span
        className={`am-legend__word am-legend__word--${k}`}
        data-off={on ? undefined : 'true'}
        title={title}
      >
        {children}
      </span>
    );
  }
  return (
    <button
      type='button'
      className={`am-legend__word am-legend__word--${k}`}
      aria-pressed={on ? 'true' : 'false'}
      title={title}
      onClick={() => onToggle(k)}
    >
      {children}
    </button>
  );
}

/**
 * The legend: the series as coloured words in a centred row (Pressure, Weight, Temperature, Flow),
 * each kept on one line. A word toggles its series (aria-pressed); its title says the unit and the
 * side of its axis.
 *
 * @param {object} props
 * @param {{pressure?: boolean, weight?: boolean, temperature?: boolean, flow?: boolean}} props.show
 * @param {(key: 'pressure'|'weight'|'temperature'|'flow') => void} [props.onToggle]
 * @param {boolean} [props.flow] include Flow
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
  const { t } = useLingui();
  const visible = { ...DEFAULT_SHOW, ...show };
  const [lo, hi] = temperatureRange;
  const words = [
    { k: 'pressure', label: t`Pressure`, title: t`Pressure in bar, left axis` },
    { k: 'weight', label: t`Weight`, title: t`Weight in grams, right axis` },
    { k: 'temperature', label: t`Temperature`, title: t`Temperature, ${lo} to ${hi} °C` },
    ...(flow
      ? [{ k: 'flow', label: t`Flow`, title: t`Flow in millilitres per second, left axis` }]
      : []),
  ];
  return (
    <div className={`am-legend ${className}`} role='group' aria-label={t`Chart series`}>
      {words.map(w => (
        <LegendWord key={w.k} k={w.k} on={visible[w.k]} onToggle={onToggle} title={w.title}>
          {w.label}
        </LegendWord>
      ))}
    </div>
  );
}
