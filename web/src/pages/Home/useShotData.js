// Data for the dashboard's shot column: the live shot from the status history, the recent shots
// from the history index, one shot's samples from its .slog, and the finished-shot stats.
import { useContext, useEffect, useRef, useState } from 'preact/hooks';
import { ApiServiceContext } from '../../services/ApiService.js';
import { parseBinaryIndex, indexToShotList } from '../ShotHistory/parseBinaryIndex.js';
import { parseBinaryShot } from '../ShotHistory/parseBinaryShot.js';
import { slogToChart } from './format.js';

/**
 * The shot being pulled, rebuilt from `machine.history` (Date timestamps, 2 Hz) as seconds from
 * the shot start. Phase starts are recorded as the phase name changes. The data is kept after
 * the shot finishes, until the process is cleared.
 *
 * @returns {{samples: object[], phases: {t: number, name: string}[], start: number,
 *   elapsed: number, active: boolean} | null}
 */
export function useLiveShot({ process, isBrewing, history, statusTime }) {
  const shot = useRef(null); // { start, phases, lastName, lastElapsed }
  const brewShot = isBrewing && !!process && !process.u && (process.e ?? 0) > 0;
  const active = brewShot && !!process.a;

  if (!brewShot) {
    shot.current = null;
    return null;
  }

  const elapsed = process.e ?? 0;
  const now = statusTime instanceof Date ? statusTime.getTime() : Date.now();
  const current = shot.current;
  if (!current || (active && elapsed + 1500 < current.lastElapsed)) {
    // A new shot (or the first frame after a reload): anchor its start on this frame.
    shot.current = {
      start: now - elapsed,
      phases: [{ t: 0, name: process.l || '' }],
      lastName: process.l || '',
      lastElapsed: elapsed,
    };
  } else {
    if (active && process.l && process.l !== current.lastName) {
      current.phases = [...current.phases, { t: elapsed / 1000, name: process.l }];
      current.lastName = process.l;
    }
    current.lastElapsed = elapsed;
  }

  const { start, phases, lastElapsed } = shot.current;
  const end = start + (active ? Number.POSITIVE_INFINITY : lastElapsed + 400);
  const samples = [];
  for (const h of history) {
    const ts = h.timestamp instanceof Date ? h.timestamp.getTime() : Number(h.timestamp);
    if (!Number.isFinite(ts) || ts < start - 400 || ts > end) continue;
    samples.push({
      t: Math.max(0, (ts - start) / 1000),
      pressure: h.currentPressure,
      flow: h.currentFlow,
      weight: h.currentWeight > 0 ? h.currentWeight : undefined,
      temperature: h.currentTemperature,
    });
  }
  return { samples, phases, start, elapsed: active ? elapsed : lastElapsed, active };
}

/**
 * The newest shots from the history index (recent.bin), refreshed when the firmware confirms a
 * shot was saved (evt:history-shot-saved, after the scale settled).
 */
export function useRecentShots(limit) {
  const apiService = useContext(ApiServiceContext);
  const [state, setState] = useState({ shots: [], loading: true, error: false });
  const [refresh, setRefresh] = useState(0);

  useEffect(() => {
    if (!apiService) return undefined;
    const id = apiService.on('evt:history-shot-saved', () => setRefresh(k => k + 1));
    return () => apiService.off('evt:history-shot-saved', id);
  }, [apiService]);

  useEffect(() => {
    let cancelled = false;
    setState(s => ({ ...s, loading: true }));
    fetch(`/api/history/recent.bin?limit=${limit}`)
      .then(res => (res.ok ? res.arrayBuffer() : Promise.reject(new Error(String(res.status)))))
      .then(buf => {
        if (cancelled) return;
        const shots = indexToShotList(parseBinaryIndex(buf)).slice(0, limit);
        setState({ shots, loading: false, error: false });
      })
      .catch(() => {
        if (!cancelled) setState(s => ({ ...s, loading: false, error: true }));
      });
    return () => {
      cancelled = true;
    };
  }, [limit, refresh]);

  return { ...state, reload: () => setRefresh(k => k + 1) };
}

/** One shot's samples from `/api/history/<id>.slog`, for the "Last shot" chart. */
export function useShotSamples(id) {
  const [data, setData] = useState(null);
  useEffect(() => {
    if (!id) {
      setData(null);
      return undefined;
    }
    let cancelled = false;
    fetch(`/api/history/${String(id).padStart(6, '0')}.slog`)
      .then(res => (res.ok ? res.arrayBuffer() : null))
      .then(buf => {
        if (cancelled || !buf) return;
        setData({ id, ...slogToChart(parseBinaryShot(buf, id)) });
      })
      .catch(() => {
        if (!cancelled) setData(null);
      });
    return () => {
      cancelled = true;
    };
  }, [id]);
  return data && data.id === id ? data : null;
}

/**
 * Peak pressure and average flow of the shot that just finished. The live event only fires once,
 * so a reload on a finished shot falls back to the newest history entry.
 */
export function useFinishedStats({ isActive, isFinished, isBrewing }) {
  const apiService = useContext(ApiServiceContext);
  const [stats, setStats] = useState(null);

  useEffect(() => {
    if (!apiService) return undefined;
    const id = apiService.on('evt:shot-finished-stats', msg =>
      setStats({
        maxPressure: msg.maxPressure > 0 ? msg.maxPressure : null,
        avgFlow: msg.avgFlow > 0 ? msg.avgFlow : null,
      }),
    );
    return () => apiService.off('evt:shot-finished-stats', id);
  }, [apiService]);

  useEffect(() => {
    if (isActive) setStats(null);
  }, [isActive]);

  useEffect(() => {
    if (!isFinished || !isBrewing || stats !== null) return undefined;
    let cancelled = false;
    fetch('/api/history/recent.bin?limit=1')
      .then(res => (res.ok ? res.arrayBuffer() : null))
      .then(buf => {
        if (cancelled || !buf) return;
        const [latest] = indexToShotList(parseBinaryIndex(buf));
        if (latest) setStats({ maxPressure: latest.maxPressure, avgFlow: latest.avgFlow });
      })
      .catch(() => {});
    return () => {
      cancelled = true;
    };
  }, [isFinished, isBrewing, stats]);

  return stats;
}

/** The selected profile, loaded in full (phases, description) whenever the selection changes. */
export function useSelectedProfile(id) {
  const apiService = useContext(ApiServiceContext);
  const [profile, setProfile] = useState(null);
  useEffect(() => {
    if (!id || !apiService) {
      setProfile(null);
      return undefined;
    }
    let cancelled = false;
    apiService
      .request({ tp: 'req:profiles:load', id })
      .then(res => !cancelled && setProfile(res?.profile ?? null))
      .catch(() => !cancelled && setProfile(null));
    return () => {
      cancelled = true;
    };
  }, [id, apiService]);
  return profile;
}

/**
 * How long the boiler has held its target, for "Ready, steady for 6 minutes". Counted from when
 * this page saw the temperature settle within 1 °C.
 */
export function useSteadySince(current, target, enabled) {
  const since = useRef(null);
  const steady =
    enabled &&
    Number.isFinite(current) &&
    Number.isFinite(target) &&
    target > 0 &&
    Math.abs(current - target) < 1;
  if (!steady) since.current = null;
  else if (since.current === null) since.current = Date.now();
  return steady ? since.current : null;
}
