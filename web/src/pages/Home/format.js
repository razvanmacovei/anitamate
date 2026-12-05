// Pure helpers for the Machine page: the boiler's way to its target, shot dates and chart ranges.
import { t } from '@lingui/core/macro';
import { BLOOM, READY_BAND } from '../../ui/index.js';

const isNum = v => typeof v === 'number' && Number.isFinite(v);

// The heating fraction starts from room temperature, as on the panel (prototype heatK, TMIN).
const ROOM = 20;

/**
 * Where the boiler is against its target (plan 8, spec v3.3): 'ready' within READY_BAND degrees,
 * 'warming' below, 'cooling' above, null when either value is missing.
 */
export function boilerState(current, target) {
  if (!isNum(current) || !isNum(target) || target <= 0) return null;
  if (current < target - READY_BAND) return 'warming';
  if (current > target + READY_BAND) return 'cooling';
  return 'ready';
}

/** 0..1, how far the boiler has come from room temperature to its target (the disc's core). */
export function heatFraction(current, target) {
  if (!isNum(current) || !isNum(target) || target <= ROOM) return 0;
  return Math.max(0, Math.min(1, (current - ROOM) / (target - ROOM)));
}

/** The Bloom's openness while heating: a bud that grows with the boiler (plan 4.2). */
export function heatOpenness(current, target) {
  return BLOOM.P_REST * Math.pow(heatFraction(current, target), 1 / 0.7);
}

/**
 * The shot's verdict against its time window (target time minus 3 s to plus 4 s, plan 11.4):
 * 'short' under 3 s, then 'fast', 'good', 'slow'; null without a target time.
 */
export function shotZone(seconds, targetSeconds) {
  if (!isNum(seconds) || !isNum(targetSeconds) || targetSeconds <= 0) return null;
  if (seconds < 3) return 'short';
  if (seconds < targetSeconds - 3) return 'fast';
  if (seconds <= targetSeconds + 4) return 'good';
  return 'slow';
}

/** Temperature band of the chart: 80 to 100 °C around espresso, re-centred for other targets. */
export function temperatureRange(target) {
  if (!isNum(target) || target <= 0 || (target >= 85 && target <= 95)) return [80, 100];
  const centre = Math.round(target / 5) * 5;
  return [centre - 10, centre + 10];
}

const DAY_MS = 86400000;

/** "Today", "Yesterday", a weekday within the last week, else a short date. */
export function dayLabel(epochSeconds) {
  if (!epochSeconds || epochSeconds < 10000) return '';
  const d = new Date(epochSeconds * 1000);
  const now = new Date();
  const day = new Date(d.getFullYear(), d.getMonth(), d.getDate());
  const today = new Date(now.getFullYear(), now.getMonth(), now.getDate());
  const diff = Math.round((today - day) / DAY_MS);
  if (diff === 0) return t`Today`;
  if (diff === 1) return t`Yesterday`;
  if (diff > 1 && diff < 7) return d.toLocaleDateString([], { weekday: 'long' });
  return d.toLocaleDateString([], { day: 'numeric', month: 'short' });
}

/** "Today, 07:48" */
export function shotWhen(epochSeconds, hour12) {
  const day = dayLabel(epochSeconds);
  if (!day) return '';
  const time = new Date(epochSeconds * 1000).toLocaleTimeString([], {
    hour: '2-digit',
    minute: '2-digit',
    hour12,
  });
  return `${day}, ${time}`;
}

/**
 * Parsed `.slog` shot (parseBinaryShot) to RecorderChart samples and phases, in seconds from the
 * shot start.
 */
export function slogToChart(shot) {
  const raw = Array.isArray(shot?.samples) ? shot.samples : [];
  if (!raw.length) return { samples: [], phases: [] };
  const t0 = isNum(raw[0].t) ? raw[0].t : 0;
  const samples = raw.map(s => ({
    t: ((s.t ?? 0) - t0) / 1000,
    pressure: s.cp,
    flow: s.fl,
    weight: s.v > 0 ? s.v : undefined,
    temperature: s.ct,
  }));
  const phases = (shot.phaseTransitions ?? [])
    .map(tr => ({ t: samples[tr.sampleIndex]?.t ?? null, name: tr.phaseName }))
    .filter(p => p.t !== null);
  if (!phases.length && raw[0].phaseName) phases.push({ t: 0, name: raw[0].phaseName });
  return { samples, phases };
}
