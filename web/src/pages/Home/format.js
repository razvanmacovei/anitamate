// Pure helpers for the Machine dashboard: profile facts, shot dates and chart ranges.
import { plural, t } from '@lingui/core/macro';

const isNum = v => typeof v === 'number' && Number.isFinite(v);

/**
 * What the dashboard reads from a loaded profile: the main pressure target (the rust index on the
 * pressure arc while idle) and where pre-infusion ends as a fraction of the total time (the phase
 * mark on the ruler for time-based shots).
 */
export function profileFacts(profile) {
  const phases = Array.isArray(profile?.phases) ? profile.phases : [];
  let pressure = null;
  let total = 0;
  let preinfusion = 0;
  for (const phase of phases) {
    const pump = phase?.pump;
    if (pump && typeof pump === 'object' && pump.target !== 'flow' && isNum(pump.pressure)) {
      pressure = pressure === null ? pump.pressure : Math.max(pressure, pump.pressure);
    }
    const duration = isNum(phase?.duration) ? phase.duration : 0;
    total += duration;
    if (phase?.phase === 'preinfusion') preinfusion += duration;
  }
  const boundary = total > 0 && preinfusion > 0 && preinfusion < total ? preinfusion / total : null;
  return { pressure: pressure > 0 ? pressure : null, boundary };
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

const MINUTE = 60000;

/**
 * "Ready, steady for 6 minutes" / "Heating, 78 of 93 °C" for the boiler in the current mode. While
 * the firmware still flags the temperature as unstable, on target reads "Settling at 93 °C", never
 * "Ready".
 */
export function boilerSentence(current, target, steadySince, now = Date.now(), unstable = false) {
  if (!isNum(current) || !isNum(target) || target <= 0) return '';
  const c = current.toFixed(0);
  const tg = target.toFixed(0);
  if (Math.abs(current - target) < 1) {
    if (unstable) return t`Settling at ${tg} °C`;
    const minutes = steadySince ? Math.floor((now - steadySince) / MINUTE) : 0;
    return minutes >= 1
      ? plural(minutes, {
          one: 'Ready, steady for # minute',
          other: 'Ready, steady for # minutes',
        })
      : t`Ready`;
  }
  return current < target ? t`Heating, ${c} of ${tg} °C` : t`Cooling, ${c} of ${tg} °C`;
}
