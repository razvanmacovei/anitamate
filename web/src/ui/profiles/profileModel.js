// Pure helpers for the profile list and editor: pump modes, the curve model (the same model the
// legacy ExtendedProfileChart drew: per-phase ramps with the firmware's easing curves, "-1" holds
// the previous value), summaries, reorder maths and templates. No JSX, no side effects.
import { msg } from '@lingui/core/macro';

// Stop conditions a pro phase can carry (labels and units as in the legacy editor).
export const TARGET_TYPES = [
  { label: msg`Water drawn`, type: 'pumped', operator: 'gte', unit: 'ml' },
  { label: msg`Weight reached`, type: 'volumetric', operator: 'gte', unit: 'g' },
  { label: msg`Ratio reached`, type: 'ratio', operator: 'gte', unit: '1:', unitPosition: 'left' },
  { label: msg`Pressure above`, type: 'pressure', operator: 'gte', unit: 'bar' },
  { label: msg`Pressure below`, type: 'pressure', operator: 'lte', unit: 'bar' },
  { label: msg`Flow above`, type: 'flow', operator: 'gte', unit: 'ml/s' },
  { label: msg`Flow below`, type: 'flow', operator: 'lte', unit: 'ml/s' },
];

export function targetTypeOf(target) {
  return (
    TARGET_TYPES.find(
      tt => tt.type === target?.type && tt.operator === (target?.operator || 'gte'),
    ) || TARGET_TYPES[0]
  );
}

export const RAMP_STYLES = [
  { value: 'instant', label: msg({ message: 'Instant', context: 'ramp style' }) },
  { value: 'linear', label: msg({ message: 'Linear', context: 'ramp style' }) },
  { value: 'ease-in', label: msg`Ease in` },
  { value: 'ease-out', label: msg`Ease out` },
  { value: 'ease-in-out', label: msg`Ease in and out` },
];

export const num = (value, fallback = 0) => {
  const n = typeof value === 'number' ? value : Number.parseFloat(value);
  return Number.isFinite(n) ? n : fallback;
};

const isObjectPump = pump => pump !== null && typeof pump === 'object';

/** 'off' | 'power' | 'pressure' | 'flow' | 'hold-pressure' | 'hold-flow' (legacy semantics). */
export function pumpMode(phase) {
  const pump = phase?.pump;
  if (!isObjectPump(pump)) return num(pump, 100) === 0 ? 'off' : 'power';
  if (pump.target === 'pressure') return pump.pressure === -1 ? 'hold-pressure' : 'pressure';
  if (pump.target === 'flow') return pump.flow === -1 ? 'hold-flow' : 'flow';
  return pump.target;
}

/** The pump mode without the hold distinction: 'off' | 'power' | 'pressure' | 'flow'. */
export function pumpKind(phase) {
  const mode = pumpMode(phase);
  if (mode === 'hold-pressure') return 'pressure';
  if (mode === 'hold-flow') return 'flow';
  return mode;
}

export function pumpPower(phase) {
  return isObjectPump(phase?.pump) ? 100 : num(phase?.pump, 100);
}

export function phaseDuration(phase) {
  return Math.max(0, num(phase?.duration, 0));
}

export function totalDuration(phases) {
  return (phases || []).reduce((sum, p) => sum + phaseDuration(p), 0);
}

// Easing curves of the firmware (same as the legacy chart).
export function applyEasing(t, type) {
  if (t <= 0) return 0;
  if (t >= 1) return 1;
  switch (type) {
    case 'linear':
      return t;
    case 'ease-in':
      return t * t;
    case 'ease-out':
      return 1 - (1 - t) * (1 - t);
    case 'ease-in-out':
      return t < 0.5 ? 2 * t * t : 1 - 2 * (1 - t) * (1 - t);
    case 'instant':
    default:
      return 1;
  }
}

// A phase without a transition (or with an unknown type) is instant on the machine
// (models/profile.h), so the curve draws it that way.
export function rampType(phase) {
  const type = phase?.transition?.type;
  return RAMP_STYLES.some(s => s.value === type) ? type : 'instant';
}

/** Length of a phase's ramp in seconds, as the model uses it (0 for instant). */
export function rampSeconds(phase) {
  const type = rampType(phase);
  if (type === 'instant') return 0;
  return num(phase?.transition?.duration, 0) || phaseDuration(phase);
}

export const AXIS_MAX = { pressure: 12, flow: 10, power: 100 };

/**
 * The profile as a timeline. For every phase: start and end time, the pump kind, the value the
 * pump targets on that kind's scale, the ramp, and a polyline of [t, value] for the curve.
 * Pressure / flow follow the legacy chart model exactly (start from where the previous phase left
 * the quantity, ease toward the target, -1 holds the value reached so far).
 */
export function profileTimeline(phases) {
  const list = Array.isArray(phases) ? phases : [];
  const out = [];
  let time = 0;
  let pressure = 0;
  let flow = 0;
  let lastPower = 0;
  let lastKind = null;
  for (let i = 0; i < list.length; i++) {
    const phase = list[i];
    const kind = pumpKind(phase);
    const duration = phaseDuration(phase);
    const pump = isObjectPump(phase.pump) ? phase.pump : null;
    const startPressure = pressure;
    const startFlow = flow;
    const effPressure = pump?.pressure === -1 ? startPressure : num(pump?.pressure, 0);
    const effFlow = pump?.flow === -1 ? startFlow : num(pump?.flow, 0);
    const type = rampType(phase);
    const ramp = rampSeconds(phase);
    const valueAt = s => {
      const alpha = applyEasing(ramp > 0 ? s / ramp : s > 0 ? 1 : 0, ramp > 0 ? type : 'instant');
      return {
        pressure:
          pump?.target === 'pressure'
            ? startPressure + (effPressure - startPressure) * alpha
            : num(pump?.pressure, 0),
        flow:
          pump?.target === 'flow' ? startFlow + (effFlow - startFlow) * alpha : num(pump?.flow, 0),
      };
    };

    const series = s => {
      if (kind === 'pressure') return valueAt(s).pressure;
      if (kind === 'flow') return valueAt(s).flow;
      if (kind === 'power') return pumpPower(phase);
      return 0;
    };
    // Power and off are steps: they start where a power / off trace before them ended.
    const startValue =
      kind === 'pressure'
        ? startPressure
        : kind === 'flow'
          ? startFlow
          : lastKind === 'power' || lastKind === 'off'
            ? lastPower
            : 0;

    const points = [[time, startValue]];
    const rampEnd = Math.min(ramp, duration);
    if ((kind === 'pressure' || kind === 'flow') && rampEnd > 0) {
      const steps = Math.max(2, Math.min(24, Math.ceil(rampEnd * 4)));
      for (let k = 1; k <= steps; k++) {
        const s = (rampEnd * k) / steps;
        points.push([time + s, series(s)]);
      }
    } else {
      // Instant (or a pump without a ramp): a vertical step at the phase start.
      points.push([time, series(1e-6)]);
    }
    const endValue = series(duration);
    points.push([time + duration, endValue]);

    const handleValue = kind === 'power' ? pumpPower(phase) : series(rampEnd || 1e-6);
    out.push({
      index: i,
      phase,
      kind,
      start: time,
      end: time + duration,
      duration,
      ramp,
      rampEnd,
      target:
        kind === 'pressure'
          ? effPressure
          : kind === 'flow'
            ? effFlow
            : kind === 'power'
              ? pumpPower(phase)
              : 0,
      handle: { t: time + rampEnd, value: handleValue },
      points,
    });

    const end = valueAt(duration);
    pressure = end.pressure;
    flow = end.flow;
    lastPower = kind === 'power' ? pumpPower(phase) : 0;
    lastKind = kind;
    time += duration;
  }
  return { phases: out, duration: time };
}

/** Which quantity the curve's left (and right) axis shows for these phases. */
export function curveAxes(timeline) {
  const kinds = new Set(timeline.phases.map(p => p.kind));
  if (kinds.has('pressure')) return { left: 'pressure', right: kinds.has('flow') ? 'flow' : null };
  if (kinds.has('flow')) return { left: 'flow', right: null };
  if (kinds.has('power')) return { left: 'power', right: null };
  return { left: 'pressure', right: null };
}

/** Points for a list sparkline: every phase's trace normalised to its own scale (0..1). */
export function sparklinePoints(phases) {
  const timeline = profileTimeline(phases);
  const pts = [];
  for (const p of timeline.phases) {
    const max = AXIS_MAX[p.kind] ?? 12;
    for (const [t, v] of p.points) pts.push([t, Math.max(0, Math.min(1, v / max))]);
  }
  if (pts.length === 1) pts.push([pts[0][0] + 1, pts[0][1]]);
  return { points: pts, duration: timeline.duration };
}

/** The final weight stop: the last volumetric target, searching from the last phase. */
export function finalWeightTarget(phases) {
  const list = Array.isArray(phases) ? phases : [];
  for (let i = list.length - 1; i >= 0; i--) {
    const target = (list[i]?.targets || []).find(tg => tg.type === 'volumetric');
    if (target) return { phaseIndex: i, target, value: num(target.value, 0) };
  }
  return null;
}

// The profile as the machine's screen draws it (firmware ui/anita/ViewModel.cpp fillProfile, round 13): pressure over
// a typical shot. Phases end on targets, so their durations are maximums: preinfusion phases count at most 6 s, brew
// phases 10 s, and the last phase fills up to 30 s (at least 8). A flow phase sits at its pressure limit, else at the
// pressure it exits on, else 2 bar; a simple phase's pump power maps onto 0..9.5 bar; -1 keeps the previous pressure.
const TYPICAL = { preinfusion: 6, brew: 10, shot: 30, lastMin: 8, fullPump: 9.5, flowBar: 2 };

function typicalPressure(phase, previous) {
  const pump = phase?.pump;
  if (!isObjectPump(pump)) return (TYPICAL.fullPump * num(pump, 100)) / 100;
  const p = num(pump.pressure, 0);
  if (p < 0) return previous;
  if (pump.target === 'pressure' || p > 0) return p;
  if (num(pump.flow, 0) <= 0) return 0;
  const exit = (phase.targets || []).find(
    t => t.type === 'pressure' && (t.operator || 'gte') === 'gte',
  );
  return exit ? num(exit.value, TYPICAL.flowBar) : TYPICAL.flowBar;
}

/** {points: [[t, bar]], duration, peak}: the typical shot's pressure, the same curve as on the machine. */
export function typicalCurve(phases) {
  const list = Array.isArray(phases) ? phases : [];
  const points = [[0, 0]];
  let t = 0;
  let p = 0;
  let peak = 0;
  list.forEach((phase, i) => {
    const target = typicalPressure(phase, p);
    const max = Math.max(0, num(phase?.duration, 0));
    const d =
      i === list.length - 1
        ? Math.min(max > 0 ? max : TYPICAL.shot, Math.max(TYPICAL.lastMin, TYPICAL.shot - t))
        : Math.min(max, phase?.phase === 'preinfusion' ? TYPICAL.preinfusion : TYPICAL.brew);
    const type = phase?.transition?.type || 'instant';
    // the ramp's own length (or the whole undrawn phase); longer than the drawn time, it is drawn only part way
    const ramp =
      type === 'instant'
        ? 0
        : num(phase?.transition?.duration, 0) > 0
          ? num(phase.transition.duration, 0)
          : max;
    const end = ramp > d && d > 0 ? p + ((target - p) * d) / ramp : target;
    if (ramp <= 0) {
      if (target !== p) points.push([t, target]);
    } else if (ramp < d) {
      points.push([t + ramp, target]);
    }
    peak = Math.max(peak, p, end);
    t += d;
    points.push([t, end]);
    p = end;
  });
  return { points, duration: t, peak };
}

/** Figures of a list row: temperature, final weight, total time. */
export function profileSummary(profile) {
  const phases = Array.isArray(profile?.phases) ? profile.phases : [];
  const weight = finalWeightTarget(phases);
  return {
    temperature: num(profile?.temperature, 0),
    weight: weight && weight.value > 0 ? weight.value : null,
    duration: typicalCurve(phases).duration, // a typical shot, as on the machine (not the phases' maximums)
    phases: phases.length,
  };
}

/** Utility profiles carry a "[Utility] " prefix on the machine; the Care group says it already. */
export function displayLabel(profile, inCareGroup = false) {
  const label = profile?.label ?? '';
  return inCareGroup ? label.replace(/^\[utility\]\s*/i, '') : label;
}

/**
 * Reorders the items of one group (given as ids in their new order) inside the full list: the
 * group's members swap into the slots they already occupy, so every other profile keeps its
 * place. Utility profiles stay after the others (legacy rule).
 */
export function reorderWithinGroup(all, groupIds) {
  const set = new Set(groupIds);
  const byId = new Map(all.map(p => [p.id, p]));
  const slots = [];
  all.forEach((p, i) => {
    if (set.has(p.id)) slots.push(i);
  });
  const next = [...all];
  slots.forEach((slot, k) => {
    next[slot] = byId.get(groupIds[k]);
  });
  return normalizeOrder(next);
}

export function normalizeOrder(list) {
  return [...list.filter(p => !p.utility), ...list.filter(p => p.utility)];
}

export function moveToEdge(all, id, edge) {
  const idx = all.findIndex(p => p.id === id);
  if (idx === -1) return all;
  if (edge === 'top' && idx === 0) return all;
  if (edge === 'bottom' && idx === all.length - 1) return all;
  const item = all[idx];
  const rest = [...all.slice(0, idx), ...all.slice(idx + 1)];
  return normalizeOrder(edge === 'top' ? [item, ...rest] : [...rest, item]);
}

/** A profile as exported to a file or duplicated: no machine bookkeeping fields. */
export function stripMachineFields(profile) {
  const copy = { ...profile };
  delete copy.id;
  delete copy.selected;
  delete copy.favorite;
  return copy;
}

// Templates (data, stored on the machine as typed; kept from the legacy editor).
export function newProfileTemplate() {
  return {
    label: 'New Profile',
    description: '',
    temperature: 93,
    phases: [
      {
        name: 'Pump',
        phase: 'preinfusion',
        valve: 1,
        pump: 100,
        duration: 3,
        transition: { type: 'instant', duration: 0, adaptive: true },
        targets: [],
      },
      {
        name: 'Bloom',
        phase: 'preinfusion',
        valve: 1,
        pump: 0,
        duration: 5,
        transition: { type: 'instant', duration: 0, adaptive: true },
        targets: [],
      },
      {
        name: 'Pump',
        phase: 'brew',
        valve: 1,
        pump: 100,
        duration: 20,
        targets: [{ type: 'volumetric', value: 36 }],
        transition: { type: 'instant', duration: 0, adaptive: true },
      },
    ],
  };
}

export function newPhase(type) {
  const phase = { phase: 'brew', name: 'New Phase', pump: 100, valve: 1, duration: 0, targets: [] };
  if (type === 'pro') {
    phase.transition = { type: 'instant', duration: 0, adaptive: true, target: 'time' };
  }
  return phase;
}

/** Rounds to the step's precision so +/- never produces 8.999999. */
export function roundTo(value, step) {
  const decimals = String(step).includes('.') ? String(step).split('.')[1].length : 0;
  return Number(Number(value).toFixed(Math.min(6, decimals + 1)));
}

export function decimalsFor(value, base = 0) {
  if (!Number.isFinite(value)) return base;
  const text = String(Math.round(value * 100) / 100);
  const d = text.includes('.') ? text.split('.')[1].length : 0;
  return Math.max(base, Math.min(2, d));
}
