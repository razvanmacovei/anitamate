import { useEffect, useRef, useState } from 'preact/hooks';
import { useLingui } from '@lingui/react/macro';
import { Glyph, GlyphButton, StageAt, StageText } from '../../ui/index.js';
import { boilerState } from './format.js';
import { ReadyWord, RiseLine, SIZE } from './StageParts.jsx';
import { TopLine } from './StageViews.jsx';
import { useClock } from './useClock.js';
import { modeLabel } from './utils.js';

// The three circles in a triangle (prototype SCR.home): Brew on top, Steam and Water below.
const SPOTS = {
  3: [
    [240, 172],
    [168, 298],
    [312, 298],
  ],
  2: [
    [168, 236],
    [312, 236],
  ],
  1: [[240, 236]],
};
const RING_R = 61.25; // 124 / 2 - 0.75, in the circle's own 124 box

// Round 8: turning off takes a long press on the power glyph. Held this long it turns off; let go
// sooner and nothing happens. A tap shorter than TAP_MS only says "Hold to turn off". A finger
// that slides more than SLOP units off the glyph cancels, like the panel.
export const HOLD_MS = 900;
const TAP_MS = 250;
const SLOP = 16;
// A click arriving this soon after a press we handled ourselves is that press's own click.
const CLICK_AFTER_MS = 600;
// Assistive tech that clicks without a press (a screen reader's activate): a second click within
// this long confirms.
const CONFIRM_MS = 4000;

/**
 * The menu's power glyph (prototype 'powerHold'). Mouse, touch and pen hold it down; the keyboard
 * holds Enter or Space, the same 900 ms, so a stray key press never turns the machine off. While
 * held, a 2-unit cream ring (radius 22) draws clockwise from 12 o'clock; it is the CSS animation
 * only, the timer decides. A screen reader's activate sends a bare click with no press to hold, so
 * that path confirms instead: the first click says "Press again to turn off", a second one within
 * 4 s turns it off.
 */
function PowerHold({ label, onHint, onPowerOff }) {
  const { t } = useLingui();
  const [holding, setHolding] = useState(false);
  const hold = useRef({ t0: 0, timer: 0, x: 0, y: 0, released: 0, armed: 0 });

  const stop = () => {
    clearTimeout(hold.current.timer);
    hold.current.timer = 0;
    hold.current.t0 = 0;
    setHolding(false);
  };
  useEffect(() => () => clearTimeout(hold.current.timer), []);

  const start = (x = 0, y = 0) => {
    stop();
    Object.assign(hold.current, { t0: Date.now(), x, y });
    hold.current.timer = setTimeout(() => {
      stop();
      onPowerOff();
    }, HOLD_MS);
    setHolding(true);
  };
  // Let go: before TAP_MS it was a tap (say how), later it was a hold given up (nothing).
  const release = () => {
    const { t0 } = hold.current;
    if (!t0) return;
    stop();
    hold.current.released = Date.now();
    if (Date.now() - t0 < TAP_MS) onHint(t`Hold to turn off`);
  };
  const cancel = () => {
    if (hold.current.t0) hold.current.released = Date.now();
    stop();
  };

  const onPointerDown = e => {
    if (e.button !== 0) return;
    try {
      e.currentTarget.setPointerCapture(e.pointerId); // keep the release even off the glyph
    } catch {
      // A pointer the browser no longer tracks: the hold still runs, pointerup still ends it.
    }
    start(e.clientX, e.clientY);
  };
  const onPointerMove = e => {
    if (!hold.current.t0) return;
    // One design unit in px: the Stage is 480 units wide.
    const unit = (e.currentTarget.closest('.am-stage')?.clientWidth ?? 480) / 480;
    const moved = Math.hypot(e.clientX - hold.current.x, e.clientY - hold.current.y);
    if (moved > SLOP * unit) cancel();
  };
  const isKey = e => e.key === 'Enter' || e.key === ' ';
  const onKeyDown = e => {
    if (!isKey(e)) return;
    e.preventDefault(); // no click: the hold decides
    if (!e.repeat) start();
  };
  const onKeyUp = e => {
    if (!isKey(e)) return;
    e.preventDefault();
    release();
  };
  const onClick = () => {
    const h = hold.current;
    if (h.t0 || Date.now() - h.released < CLICK_AFTER_MS) return;
    if (Date.now() - h.armed < CONFIRM_MS) {
      h.armed = 0;
      onPowerOff();
      return;
    }
    h.armed = Date.now();
    onHint(t`Press again to turn off`);
  };

  return (
    <span className={`hm-hold ${holding ? 'hm-hold--on' : ''}`}>
      <GlyphButton
        glyph='power'
        size={25}
        label={label}
        data-pressed={holding ? 'true' : undefined}
        className='hm-hold__btn'
        onPointerDown={onPointerDown}
        onPointerMove={onPointerMove}
        onPointerUp={release}
        onPointerCancel={cancel}
        onLostPointerCapture={cancel}
        onKeyDown={onKeyDown}
        onKeyUp={onKeyUp}
        onBlur={cancel}
        onContextMenu={e => e.preventDefault()}
        onClick={onClick}
      />
      {holding && (
        <svg className='hm-hold__ring' viewBox='0 0 48 48' aria-hidden='true' focusable='false'>
          <circle cx='24' cy='24' r='22' pathLength='1' />
        </svg>
      )}
    </span>
  );
}

/**
 * One mode circle: a 124 hairline ring with the mode's glyph and word. The machine's current mode:
 * cream 8 % inside, a cream ring when ready, else a faint ring. The heating itself is drawn only on
 * the left arc of the Stage (round 7), never around a circle.
 */
function ModeCircle({ x, y, glyph, label, active, state, disabled, onClick }) {
  return (
    <StageAt x={x} y={y}>
      <button
        type='button'
        className={`hm-mode ${active ? 'hm-mode--active' : ''}`}
        aria-pressed={active ? 'true' : 'false'}
        disabled={disabled}
        onClick={onClick}
      >
        <svg className='hm-mode__ring' viewBox='0 0 124 124' aria-hidden='true' focusable='false'>
          <circle
            cx='62'
            cy='62'
            r={RING_R}
            className={
              !active ? 'hm-mode__track' : state === 'ready' ? 'hm-mode__ready' : 'hm-mode__faint'
            }
          />
        </svg>
        <Glyph name={glyph} size={34} strokeWidth={1.6} className='hm-mode__glyph' />
        <span className='hm-mode__word'>{label}</span>
      </button>
    </StageAt>
  );
}

/**
 * The menu, the hub once the machine is on (round 6, prototype SCR.home): the boiler on the top
 * line, Brew / Steam / Water as circles that switch the machine's mode and open its screen, the
 * clock, and a row of glyphs: flush, grind (when there is a grinder), power off (a long press,
 * round 8). `message` takes the top line for a moment ("Hold to turn off"); `onHint` asks for one.
 */
export function ModeMenu({ ds, message, onHint, onChoose, onPowerOff }) {
  const { t } = useLingui();
  const clock = useClock();
  const clockText = clock.period ? `${clock.time} ${clock.period}` : clock.time;
  const current = ds.currentTemperature;
  const target = ds.targetTemperature;
  const boiler = boilerState(current, target);

  const circles = [];
  for (const id of [1, 2, 3]) {
    const visible = ds.visibleModes.some(m => m.id === id);
    // Dual boilers keep steam on its own heater: the Steam circle switches that heater.
    const dualSteam = id === 2 && ds.dualBoiler;
    if (!visible && !dualSteam) continue;
    const glyph = id === 1 ? 'cupTop' : id === 2 ? 'jug' : 'water';
    if (dualSteam) {
      const steamState = ds.steamActive
        ? boilerState(ds.currentSteamTemperature, ds.targetSteamTemperature)
        : null;
      circles.push({
        id,
        glyph,
        label: modeLabel(2),
        active: ds.steamActive,
        state: steamState,
        disabled: !ds.steamControlsAvailable,
        onClick: ds.toggleSteam,
      });
      continue;
    }
    circles.push({
      id,
      glyph,
      label: modeLabel(id),
      active: ds.mode === id,
      state: boiler,
      onClick: () => onChoose(id),
    });
  }
  const spots = SPOTS[circles.length] ?? SPOTS[3];

  const readyText = { 1: t`Ready`, 2: t`Steam ready`, 3: t`Water ready` }[ds.mode] ?? t`Ready`;

  const row = [
    { glyph: 'flush', label: t`Flush water`, onClick: ds.startFlush },
    ...(ds.showGrindTab
      ? [
          {
            glyph: 'grind',
            label: modeLabel(4),
            onClick: () => onChoose(4),
            pressed: ds.mode === 4,
          },
        ]
      : []),
    { glyph: 'power', hold: true },
  ];
  const gap = 64;
  const x0 = 240 - ((row.length - 1) * gap) / 2;

  return (
    <>
      <TopLine message={message}>
        {boiler === 'ready' ? (
          <ReadyWord y={80} size={SIZE.top} text={readyText} />
        ) : (
          <RiseLine y={80} current={current} target={target} />
        )}
      </TopLine>
      <div role='group' aria-label={t`Mode`}>
        {circles.map((c, i) => (
          <ModeCircle key={c.id} x={spots[i][0]} y={spots[i][1]} {...c} />
        ))}
      </div>
      <StageText y={398} size={18} min={15} className='text-latte'>
        <time>{clockText}</time>
      </StageText>
      {row.map((r, i) => (
        <StageAt key={r.glyph} x={x0 + i * gap} y={436}>
          {r.hold ? (
            <PowerHold label={t`Turn off`} onHint={onHint} onPowerOff={onPowerOff} />
          ) : (
            <GlyphButton size={25} {...r} />
          )}
        </StageAt>
      ))}
    </>
  );
}
