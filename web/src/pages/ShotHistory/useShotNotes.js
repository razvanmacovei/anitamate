import { useCallback, useEffect, useRef, useState } from 'preact/hooks';
import { calculateRatio } from './shotView.js';

const AUTOSAVE_MS = 900;

function emptyNotes(shot) {
  return {
    id: shot.id,
    rating: 0,
    beanType: '',
    doseIn: '',
    doseOut: '',
    ratio: '',
    grindSetting: '',
    balanceTaste: 'balanced',
    notes: '',
  };
}

/**
 * Shot notes with autosave (spec 5.5). Same requests and payload as the old notes card:
 * `req:history:notes:get` once on mount, `req:history:notes:save` with the whole notes object.
 * Instead of an Edit / Save / Cancel cycle every change is saved 900 ms after the last edit, on
 * blur (`flush`) and when the row closes (unmount).
 *
 * @returns {{notes: object|null, update: (field: string, value: any) => void,
 *   flush: () => void, status: 'idle'|'saving'|'saved'|'error'}}
 */
export function useShotNotes(shot, apiService, { onLoaded, onSaved } = {}) {
  const [notes, setNotes] = useState(null);
  const [status, setStatus] = useState('idle');
  const latest = useRef(null);
  const dirty = useRef(false);
  const timer = useRef(null);
  const alive = useRef(true);
  const callbacks = useRef({ onLoaded, onSaved });
  callbacks.current = { onLoaded, onSaved };

  useEffect(() => {
    alive.current = true;
    let cancelled = false;
    const load = async () => {
      let loaded = emptyNotes(shot);
      try {
        const response = await apiService.request({ tp: 'req:history:notes:get', id: shot.id });
        if (response?.notes && Object.keys(response.notes).length > 0) {
          let parsed = response.notes;
          if (typeof parsed === 'string') {
            try {
              parsed = JSON.parse(parsed);
            } catch (e) {
              console.warn('Failed to parse notes JSON:', e);
              parsed = {};
            }
          }
          loaded = { ...loaded, ...parsed };
        }
      } catch (error) {
        console.error('Failed to load notes:', error);
      }
      // Pre-populate dose out with the shot's yield, as before
      if (!loaded.doseOut && shot.volume) loaded.doseOut = shot.volume.toFixed(1);
      if (loaded.doseIn && loaded.doseOut) {
        loaded.ratio = calculateRatio(loaded.doseIn, loaded.doseOut);
      }
      if (cancelled) return;
      latest.current = loaded;
      setNotes(loaded);
      callbacks.current.onLoaded?.(loaded);
    };
    load();
    return () => {
      cancelled = true;
    };
    // Loaded once per shot
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, [shot.id]);

  const save = useCallback(async () => {
    clearTimeout(timer.current);
    timer.current = null;
    if (!dirty.current || !latest.current) return;
    dirty.current = false;
    const payload = latest.current;
    if (alive.current) setStatus('saving');
    try {
      const resp = await apiService.request({
        tp: 'req:history:notes:save',
        id: shot.id,
        notes: payload,
      });
      if (resp?.error) throw new Error(resp.error);
      if (alive.current) setStatus(dirty.current ? 'saving' : 'saved');
      callbacks.current.onSaved?.(payload);
    } catch (error) {
      console.error('Failed to save notes:', error);
      dirty.current = true;
      if (alive.current) setStatus('error');
    }
  }, [apiService, shot.id]);

  const update = useCallback(
    (field, value) => {
      if (!latest.current) return;
      const next = { ...latest.current, [field]: value };
      if (field === 'doseIn' || field === 'doseOut') {
        next.ratio = calculateRatio(next.doseIn, next.doseOut);
      }
      latest.current = next;
      dirty.current = true;
      setNotes(next);
      setStatus('idle');
      clearTimeout(timer.current);
      timer.current = setTimeout(save, AUTOSAVE_MS);
    },
    [save],
  );

  // Save what is pending when the row closes or the page is left
  useEffect(
    () => () => {
      alive.current = false;
      if (dirty.current) save();
    },
    [save],
  );

  return { notes, update, flush: save, status };
}
