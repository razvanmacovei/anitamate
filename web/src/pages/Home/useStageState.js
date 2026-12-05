import { useEffect, useRef, useState } from 'preact/hooks';
import { boilerState } from './format.js';

// The top line's short messages ("Ready at 93°", "Saved") stay this long (prototype msg.until).
const HINT_MS = 2200;
const SAVED_MS = 2500;
// After a shot the disc stays away this long, so a tap meant for Stop never starts the next one.
const DONE_QUIET_MS = 1500;
// Under this the machine is off and cool: the clock. Above it, just turned off: "Turning off".
export const OFF_TEMPERATURE = 50;

/**
 * Which screen the Stage shows (plan 7.1), from the machine's state plus what the visitor opened:
 * the menu (after turning on, or from the handle), Adjust (from the target line), the live chart
 * (a tap on the Bloom while brewing). The machine always wins: a shot, a flush or a fault takes
 * over whatever was open.
 *
 * Views: connecting, fault, flush, standby, shutdown, menu, brewing, done, adjust, brew, steam,
 * water, grind.
 */
export function useStageState({ ds, connected, systemState }) {
  const [menu, setMenu] = useState(false);
  const [adjust, setAdjust] = useState(null); // null, or the field being adjusted
  const [chart, setChart] = useState(false);
  const [msg, setMsg] = useState(null); // { text, until }
  const [, tick] = useState(0);

  const mode = ds.mode;
  const p = ds.processInfo;
  const failed = connected && systemState === 'error';
  const shot = mode === 1 && !p?.u;
  const brewing = shot && ds.isActive;
  const done = shot && ds.isFinished;
  const boiler = boilerState(ds.currentTemperature, ds.targetTemperature);

  let view;
  if (!connected || (!ds.systemReady && !failed)) view = 'connecting';
  else if (failed) view = 'fault';
  else if (ds.isFlushing) view = 'flush';
  else if (mode === 0)
    view = Number(ds.currentTemperature) > OFF_TEMPERATURE ? 'shutdown' : 'standby';
  else if (brewing) view = 'brewing';
  else if (done) view = 'done';
  else if (menu) view = 'menu';
  else if (mode === 1 && adjust) view = 'adjust';
  else if (mode === 2) view = 'steam';
  else if (mode === 3) view = 'water';
  else if (mode === 4) view = 'grind';
  else view = 'brew';

  // A process taking over closes what the visitor had open.
  useEffect(() => {
    if (ds.isActive) {
      setMenu(false);
      setAdjust(null);
    }
  }, [ds.isActive]);
  useEffect(() => {
    if (mode !== 1) setAdjust(null);
    if (mode === 0) setMenu(false);
  }, [mode]);
  useEffect(() => {
    if (!brewing && !done) setChart(false);
  }, [brewing, done]);

  // The ready moment: the boiler arrives at the mode's temperature (swell once, hero brightens).
  const readyAt = useRef(null);
  const lastBoiler = useRef(boiler);
  if (boiler !== lastBoiler.current) {
    if (boiler === 'ready' && lastBoiler.current === 'warming') readyAt.current = Date.now();
    lastBoiler.current = boiler;
  }

  // Done: the disc returns 1.5 s after the shot ended.
  const doneAt = useRef(null);
  if (done && doneAt.current === null) doneAt.current = Date.now();
  if (!done) doneAt.current = null;
  const doneQuiet = done && Date.now() - doneAt.current < DONE_QUIET_MS;
  useEffect(() => {
    if (!done) return undefined;
    const timer = setTimeout(() => tick(n => n + 1), DONE_QUIET_MS + 20);
    return () => clearTimeout(timer);
  }, [done]);

  // Messages clear themselves.
  useEffect(() => {
    if (!msg) return undefined;
    const timer = setTimeout(() => setMsg(null), Math.max(0, msg.until - Date.now()));
    return () => clearTimeout(timer);
  }, [msg]);

  const say = (text, ms = HINT_MS) => setMsg({ text, until: Date.now() + ms });

  return {
    view,
    boiler,
    readyAt: readyAt.current,
    doneQuiet,
    chart,
    adjustField: adjust,
    message: msg && msg.until > Date.now() ? msg.text : null,
    openMenu: () => {
      setAdjust(null);
      setMenu(true);
    },
    closeMenu: () => setMenu(false),
    openAdjust: field => {
      setMenu(false);
      setAdjust(field);
    },
    closeAdjust: () => setAdjust(null),
    toggleChart: () => setChart(c => !c),
    say,
    saved: text => say(text, SAVED_MS),
  };
}
