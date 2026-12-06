import { useEffect, useLayoutEffect, useRef } from 'preact/hooks';
import { BLOOM, clamp, paintBloom, smooth } from './bloom.js';
import { useReducedMotion } from '../useMediaQuery.js';

// Per state (plan 4.2): fill, scrim mix, turning, breathing ('pre' = only until 5 % of the target),
// strength, and how openness follows its target.
const STATES = {
  rest: { fill: BLOOM.FILL_REST, mix: 0, turn: 0, breath: 0, alpha: 1, follow: 'ease' },
  heat: { fill: BLOOM.FILL_REST, mix: 0, turn: 1, breath: 1, alpha: 1, follow: 'ease' },
  cool: { fill: BLOOM.FILL_REST, mix: 0, turn: 0, breath: 1, alpha: 1, follow: 'ease' },
  shot: { fill: BLOOM.FILL_A, mix: 1, turn: 1, breath: 'pre', alpha: 1, follow: 'spring' },
  done: { fill: BLOOM.FILL_A, mix: 1, turn: 0, breath: 0, alpha: 1, follow: 'hold' },
  off: { fill: BLOOM.FILL_REST, mix: 0, turn: 0, breath: 0, alpha: 0, follow: 'ease' },
};
const DEFAULT_P = { rest: BLOOM.P_REST, heat: BLOOM.P_REST, cool: 0.4, off: BLOOM.P_REST };

const TAU = { p: 0.7, spring: 0.18, fill: 0.35, mix: 0.35, alpha: 0.5, turn: 0.4, breath: 0.5 };
const ENTER_SHOT_S = 0.45;
const LEAVE_DONE_S = 1.2;
const W = (BLOOM.TURN * Math.PI) / 180;

const easeInOut = x => (x < 0.5 ? 4 * x * x * x : 1 - Math.pow(-2 * x + 2, 3) / 2);
const approach = (v, to, dt, tau) => to + (v - to) * Math.exp(-dt / tau);

// Text the petals must not cover (WCAG AA over the Bloom). Every run of text of one size is
// measured on its own (a Range per text node, merged along the line), so a big numeral and the
// small unit after it get their own scrims: small text (under 24 px) needs 4.5:1 and the petals
// all but vanish behind it; large figures only need 3:1 and keep most of the flower. Each run is a
// row of overlapping round scrims, solid out to the text's half height, then fading over a
// feather that grows with the text: no hard edge, and the petals stay whole between the lines.
const CLEAR_PAD = 4;
const CLEAR_ALPHA_SMALL = 0.97;
const CLEAR_ALPHA_LARGE = 0.8;
const LARGE_TEXT_PX = 24;
const feather = h => Math.max(22, Math.min(56, h * 0.6));

/** The text runs of an element: [{ rect, large }], neighbours of one kind on one line merged. */
function textRuns(root) {
  const runs = [];
  const walker = document.createTreeWalker(root, NodeFilter.SHOW_TEXT);
  for (let node = walker.nextNode(); node; node = walker.nextNode()) {
    if (!node.textContent.trim()) continue;
    const parent = node.parentElement;
    if (!parent || parent.closest('.sr-only')) continue;
    const style = getComputedStyle(parent);
    if (style.visibility === 'hidden' || style.opacity === '0') continue;
    const large = (parseFloat(style.fontSize) || 0) >= LARGE_TEXT_PX;
    const range = document.createRange();
    range.selectNodeContents(node);
    for (const r of range.getClientRects()) {
      if (!r.width || !r.height) continue;
      const last = runs[runs.length - 1];
      const sameLine = last && r.top < last.bottom && r.bottom > last.top;
      if (last && last.large === large && sameLine && r.left - last.right < r.height * 0.6) {
        last.left = Math.min(last.left, r.left);
        last.right = Math.max(last.right, r.right);
        last.top = Math.min(last.top, r.top);
        last.bottom = Math.max(last.bottom, r.bottom);
      } else {
        runs.push({ left: r.left, right: r.right, top: r.top, bottom: r.bottom, large });
      }
    }
  }
  return runs;
}

function capsule(out, cx, cy, w, h, alpha) {
  const inner = h / 2 + CLEAR_PAD;
  const R = inner + feather(h);
  const span = Math.max(0, w - h);
  const step = Math.max(6, R * 0.45);
  const n = Math.max(1, Math.ceil(span / step) + 1);
  for (let i = 0; i < n; i++) {
    const x = n === 1 ? cx : cx - span / 2 + (span * i) / (n - 1);
    out.push([x, cy, R, R, alpha, inner / R]);
  }
}

function holesToScrims(canvas, holes, clearText) {
  const box = canvas.getBoundingClientRect();
  if (!box.width) return null;
  const s = 480 / box.width;
  const els = [];
  for (const ref of holes ?? []) {
    const el = ref?.current ?? ref;
    if (el?.getBoundingClientRect) els.push(el);
  }
  if (clearText) {
    const stage = canvas.closest('.am-stage');
    stage?.querySelectorAll('.am-stage-text, [data-bloom-clear]').forEach(el => {
      if (!els.includes(el)) els.push(el);
    });
  }
  const out = [];
  for (const el of els) {
    // A hole inside a line that is cleared already (the hero's span in its StageText) adds nothing.
    if (els.some(other => other !== el && other.contains(el))) continue;
    for (const run of textRuns(el)) {
      capsule(
        out,
        ((run.left + run.right) / 2 - box.left) * s,
        ((run.top + run.bottom) / 2 - box.top) * s,
        (run.right - run.left) * s,
        (run.bottom - run.top) * s,
        run.large ? CLEAR_ALPHA_LARGE : CLEAR_ALPHA_SMALL,
      );
    }
  }
  return out.length ? out : null;
}

/**
 * The Bloom (plan section 4): the display's signature motion, a flower of translucent cream circles
 * drawn on a canvas behind the Stage's words. Decorative (aria-hidden): the Stage carries the
 * meaning. It animates only while something moves, so it costs nothing at rest, pauses when the
 * page is hidden or the canvas is off screen, and under reduced motion it never turns, breathes or
 * swells (openness still follows the data, without easing).
 *
 * @param {object} props
 * @param {'rest'|'heat'|'cool'|'shot'|'done'|'off'} [props.state='rest']
 * @param {number} [props.p] openness target 0..1. shot: grams / target (or seconds / target time);
 *   heat: BLOOM.P_REST * h^(1/0.7); defaults: rest and heat 0.36, cool 0.4; done holds
 * @param {any} [props.swellKey] a change plays the one "ready" swell (+6 % size, +40 % strength)
 * @param {Array<{current: HTMLElement|null}>} [props.holes] elements to keep clear (the hero, the
 *   pair, the phase word): feathered scrims are fitted to their ink boxes
 * @param {boolean} [props.clearText] also keep every StageText line of the surrounding Stage clear
 *   (and anything marked data-bloom-clear), so words over the petals keep AA contrast
 * @param {number[][]} [props.hollow] explicit quiet scrims [[cx, cy, rx, ry, alpha]] (480 space)
 * @param {number[][]} [props.scrims] explicit shot scrims
 * @param {string} [props.className]
 * @param {object} [props.style]
 */
export function Bloom({
  state = 'rest',
  p,
  swellKey,
  holes,
  clearText = false,
  hollow,
  scrims,
  className = '',
  style,
}) {
  const canvas = useRef(null);
  const reduced = useReducedMotion();
  const cfg = STATES[state] ?? STATES.rest;
  const target = clamp(Number.isFinite(p) ? p : (DEFAULT_P[state] ?? BLOOM.P_REST));

  // Everything the frame loop reads lives in one mutable object; renders only update its inputs.
  const sim = useRef(null);
  if (!sim.current) {
    const c0 = cfg;
    sim.current = {
      p: state === 'off' ? 0 : target,
      v: 0,
      rot: 0,
      turnK: c0.turn,
      breathEnv: 0,
      breathT: 0,
      fill: c0.fill,
      mix: c0.mix,
      alpha: c0.alpha,
      swellT0: null,
      tween: null,
      state,
      target,
      reduced,
      hollow: null,
      scrims: null,
      raf: 0,
      last: 0,
      visible: true,
      paint: null,
      kick: null,
    };
  }

  // Inputs from props, and the transitions that start on a state change.
  const s = sim.current;
  const prevState = s.state;
  s.target = target;
  s.reduced = reduced;
  s.cfg = cfg;
  if (prevState !== state) {
    const now = performance.now();
    if (state === 'shot' && prevState !== 'shot') {
      s.tween = { from: s.p, t0: now, dur: ENTER_SHOT_S * 1000 };
      s.v = 0;
    } else if (prevState === 'done' && state !== 'shot') {
      s.tween = { from: s.p, t0: now, dur: LEAVE_DONE_S * 1000 };
      s.v = 0;
    } else {
      s.tween = null;
    }
    s.state = state;
  }

  const firstSwell = useRef(true);
  useEffect(() => {
    if (firstSwell.current) {
      firstSwell.current = false;
      return;
    }
    if (swellKey != null && !reduced) {
      sim.current.swellT0 = performance.now();
      sim.current.kick?.();
    }
  }, [swellKey, reduced]);

  // Scrims: explicit ones, or fitted to the holes after every render (text changes move them).
  useLayoutEffect(() => {
    const el = canvas.current;
    if (!el) return;
    const fitted = holes?.length || clearText ? holesToScrims(el, holes, clearText) : null;
    s.hollow = hollow ?? fitted ?? null;
    s.scrims = scrims ?? fitted ?? null;
  });

  // The frame loop, the canvas size and the visibility observers: set up once.
  useEffect(() => {
    const el = canvas.current;
    if (!el) return undefined;
    const S = sim.current;

    const paint = () => {
      if (!el.width) return;
      let swell = 1;
      let strength = 1;
      if (S.swellT0 != null) {
        const t = (performance.now() - S.swellT0) / 1000;
        if (t < BLOOM.SWELL_T) {
          const k = Math.sin((Math.PI * t) / BLOOM.SWELL_T) ** 2;
          swell = 1 + BLOOM.SWELL_SIZE * k;
          strength = 1 + BLOOM.SWELL_STRENGTH * k;
        }
      }
      const breath =
        S.breathEnv * (0.5 - 0.5 * Math.cos((2 * Math.PI * S.breathT) / BLOOM.BREATH_T));
      paintBloom(el, {
        p: S.p,
        rot: S.rot,
        breath,
        fill: S.fill * strength,
        mix: S.mix,
        alpha: S.alpha,
        swell,
        hollow: S.hollow ?? undefined,
        scrims: S.scrims ?? undefined,
      });
    };

    // One time step; returns true while anything still moves.
    const step = (dt, now) => {
      const c = S.cfg;
      let moving = false;

      // Openness
      if (S.tween) {
        const x = clamp((now - S.tween.t0) / S.tween.dur);
        S.p = S.tween.from + (S.target - S.tween.from) * easeInOut(x);
        if (x >= 1) S.tween = null;
        moving = true;
      } else if (c.follow === 'spring') {
        // Critically damped toward the reading.
        const w0 = 1 / TAU.spring;
        const a = -2 * w0 * S.v - w0 * w0 * (S.p - S.target);
        S.v += a * dt;
        S.p += S.v * dt;
        if (Math.abs(S.p - S.target) > 1e-3 || Math.abs(S.v) > 1e-3) moving = true;
        else {
          S.p = S.target;
          S.v = 0;
        }
      } else if (c.follow === 'ease') {
        S.p = approach(S.p, S.target, dt, TAU.p);
        if (Math.abs(S.p - S.target) > 1e-3) moving = true;
        else S.p = S.target;
      }

      // Turn: starts and stops with a short ease (the turn after Stop eases out, tau 0.4 s).
      S.turnK = approach(S.turnK, c.turn, dt, TAU.turn);
      if (Math.abs(S.turnK - c.turn) < 1e-2) S.turnK = c.turn;
      if (S.turnK > 0) {
        S.rot += W * S.turnK * dt;
        moving = true;
      }

      // Breath
      const wantBreath = c.breath === 'pre' ? 1 - smooth(0, 0.05, S.p) : c.breath;
      S.breathEnv = approach(S.breathEnv, wantBreath, dt, TAU.breath);
      if (S.breathEnv < 1e-2 && wantBreath === 0) {
        S.breathEnv = 0;
        S.breathT = 0;
      } else {
        S.breathT += dt;
        moving = true;
      }

      // Strength, fill, scrim mix
      for (const [key, tau, eps] of [
        ['fill', TAU.fill, 5e-4],
        ['mix', TAU.mix, 5e-3],
        ['alpha', TAU.alpha, 5e-3],
      ]) {
        S[key] = approach(S[key], c[key], dt, tau);
        if (Math.abs(S[key] - c[key]) > eps) moving = true;
        else S[key] = c[key];
      }

      if (S.swellT0 != null) {
        if ((now - S.swellT0) / 1000 < BLOOM.SWELL_T) moving = true;
        else S.swellT0 = null;
      }
      return moving;
    };

    const frame = now => {
      S.raf = 0;
      const dt = Math.min(0.1, Math.max(0, (now - S.last) / 1000));
      S.last = now;
      const moving = step(dt, now);
      paint();
      if (moving && S.visible && !document.hidden) S.raf = requestAnimationFrame(frame);
    };

    // Reduced motion: jump to the targets and draw once; no loop.
    const settle = () => {
      const c = S.cfg;
      if (c.follow !== 'hold') S.p = S.target;
      S.v = 0;
      S.tween = null;
      S.turnK = 0;
      S.breathEnv = 0;
      S.breathT = 0;
      S.fill = c.fill;
      S.mix = c.mix;
      S.alpha = c.alpha;
      S.swellT0 = null;
      paint();
    };

    S.paint = paint;
    S.kick = () => {
      if (S.reduced) {
        settle();
        return;
      }
      if (S.raf || !S.visible || document.hidden) {
        if (!S.raf) paint();
        return;
      }
      S.last = performance.now();
      S.raf = requestAnimationFrame(frame);
    };

    const resize = () => {
      const box = el.getBoundingClientRect();
      const dpr = Math.min(window.devicePixelRatio || 1, 2);
      const w = Math.round(box.width * dpr);
      if (w > 0 && el.width !== w) {
        el.width = w;
        el.height = w;
      }
      paint();
    };
    const ro = typeof ResizeObserver !== 'undefined' ? new ResizeObserver(resize) : null;
    ro?.observe(el);
    resize();

    const io =
      typeof IntersectionObserver !== 'undefined'
        ? new IntersectionObserver(entries => {
            S.visible = entries[entries.length - 1].isIntersecting;
            if (S.visible) S.kick();
          })
        : null;
    io?.observe(el);
    const onVisibility = () => {
      if (!document.hidden) S.kick();
    };
    document.addEventListener('visibilitychange', onVisibility);

    S.kick();
    return () => {
      ro?.disconnect();
      io?.disconnect();
      document.removeEventListener('visibilitychange', onVisibility);
      if (S.raf) cancelAnimationFrame(S.raf);
      S.raf = 0;
      S.kick = null;
      S.paint = null;
    };
  }, []);

  // Any new input wakes the loop (it stops by itself once everything has settled).
  useEffect(() => {
    sim.current.kick?.();
  });

  return (
    <canvas
      ref={canvas}
      className={`am-bloom ${className}`}
      style={style}
      aria-hidden='true'
      width={0}
      height={0}
    />
  );
}
