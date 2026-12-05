// Pure helpers that turn parsed shots (parseBinaryIndex / parseBinaryShot) into what the Shots
// page draws: recorder samples in seconds, phase marks, sparkline points, day groups and the
// figures of the summary sentence. No JSX, no side effects.

const NO_TIME = 10000; // timestamps below this mean "the device had no clock"

export function hasTimestamp(shot) {
  return Number.isFinite(shot?.timestamp) && shot.timestamp >= NO_TIME;
}

function startOfDay(date) {
  return new Date(date.getFullYear(), date.getMonth(), date.getDate());
}

/** Whole calendar days between the shot and today (0 = today, 1 = yesterday). */
export function daysAgo(timestamp, now = new Date()) {
  const shotDay = startOfDay(new Date(timestamp * 1000));
  return Math.round((startOfDay(now) - shotDay) / 86400000);
}

/** Stable key of the calendar day a shot belongs to; '' for shots without a clock. */
export function dayKey(shot) {
  if (!hasTimestamp(shot)) return '';
  const d = new Date(shot.timestamp * 1000);
  return `${d.getFullYear()}-${d.getMonth()}-${d.getDate()}`;
}

/** Splits an already sorted list into consecutive runs of the same day. */
export function groupByDay(shots) {
  const groups = [];
  for (const shot of shots) {
    const key = dayKey(shot);
    const last = groups[groups.length - 1];
    if (last && last.key === key) last.shots.push(shot);
    else groups.push({ key, timestamp: hasTimestamp(shot) ? shot.timestamp : null, shots: [shot] });
  }
  return groups;
}

/** Recorder samples (seconds from the shot start) for RecorderChart. */
export function toRecorderSamples(shot) {
  const samples = Array.isArray(shot?.samples) ? shot.samples : [];
  const hasWeight = samples.some(s => s.v > 0);
  return samples.map(s => ({
    t: s.t / 1000,
    pressure: s.cp,
    flow: s.fl,
    temperature: s.ct,
    weight: hasWeight ? s.v : undefined,
  }));
}

export function shotHasWeight(shot) {
  return Array.isArray(shot?.samples) && shot.samples.some(s => s.v > 0);
}

/** Phase starts in seconds with their names (v5+ files carry them in the header). */
export function toRecorderPhases(shot) {
  const transitions = Array.isArray(shot?.phaseTransitions) ? shot.phaseTransitions : [];
  const samples = Array.isArray(shot?.samples) ? shot.samples : [];
  const interval = shot?.sampleInterval || 250;
  return transitions.map(tr => {
    const sample = samples[tr.sampleIndex];
    const ms = sample && Number.isFinite(sample.t) ? sample.t : tr.sampleIndex * interval;
    return { t: ms / 1000, name: tr.phaseName || '' };
  });
}

/** Temperature band of the chart: 80 to 100 °C unless the shot left it. */
export function temperatureRange(shot) {
  const temps = (shot?.samples || []).map(s => s.ct).filter(v => Number.isFinite(v) && v > 0);
  if (!temps.length) return [80, 100];
  const lo = Math.min(...temps);
  const hi = Math.max(...temps);
  if (lo >= 80 && hi <= 100) return [80, 100];
  const min = Math.floor((lo - 1) / 5) * 5;
  const max = Math.max(min + 10, Math.ceil((hi + 1) / 5) * 5);
  return [min, max];
}

/** Up to `count` [seconds, bar] points of the pressure trace for the row sparkline. */
export function sparkPoints(shot, count = 48) {
  const samples = Array.isArray(shot?.samples) ? shot.samples : [];
  if (samples.length < 2) return [];
  const step = Math.max(1, Math.floor(samples.length / count));
  const points = [];
  for (let i = 0; i < samples.length; i += step) {
    const s = samples[i];
    if (Number.isFinite(s.cp)) points.push([s.t / 1000, s.cp]);
  }
  const last = samples[samples.length - 1];
  if (points[points.length - 1]?.[0] !== last.t / 1000 && Number.isFinite(last.cp)) {
    points.push([last.t / 1000, last.cp]);
  }
  return points;
}

export function peakPressure(shot) {
  const samples = Array.isArray(shot?.samples) ? shot.samples : [];
  const peak = samples.reduce((m, s) => (Number.isFinite(s.cp) ? Math.max(m, s.cp) : m), 0);
  if (peak > 0) return peak;
  return Number.isFinite(shot?.maxPressure) ? shot.maxPressure : null;
}

/** Brewed by weight (true), by time (false), or unknown (null). */
export function brewedByWeight(shot) {
  const info = shot?.samples?.[0]?.systemInfo;
  return info ? !!info.shotStartedVolumetric : null;
}

export function toNumber(value) {
  const n = typeof value === 'number' ? value : parseFloat(value);
  return Number.isFinite(n) && n > 0 ? n : null;
}

/** Same rule as the old notes card: dose out / dose in with two decimals, '' when unknown. */
export function calculateRatio(doseIn, doseOut) {
  const a = toNumber(doseIn);
  const b = toNumber(doseOut);
  return a && b ? (b / a).toFixed(2) : '';
}

/** Duration in whole seconds (the list figure). */
export function durationSeconds(shot) {
  return Number.isFinite(shot?.duration) ? Math.round(shot.duration / 1000) : null;
}
