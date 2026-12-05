import { useLingui } from '@lingui/react/macro';
import { Glyph, GlyphButton, StageAt, StageText } from '../../ui/index.js';
import { boilerState, heatFraction } from './format.js';
import { ReadyWord, RiseLine, SIZE } from './StageParts.jsx';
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

/**
 * One mode circle: a 124 hairline ring with the mode's glyph and word. The machine's current mode
 * carries the boiler: cream 8 % inside, a cream ring when ready, else a faint ring with the honey
 * heating arc from 12 o'clock.
 */
function ModeCircle({ x, y, glyph, label, active, state, progress, disabled, onClick }) {
  const k = state === 'cooling' ? 1 : Math.max(0, Math.min(1, progress || 0));
  const arc = active && state !== 'ready' && k > 0.005;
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
          {arc && (
            <circle
              cx='62'
              cy='62'
              r={RING_R}
              className='hm-mode__heat'
              pathLength='100'
              stroke-dasharray={`${(k * 100).toFixed(2)} 100`}
              transform='rotate(-90 62 62)'
            />
          )}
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
 * clock, and a row of glyphs: flush, grind (when there is a grinder), power off.
 */
export function ModeMenu({ ds, onChoose, onPowerOff }) {
  const { t } = useLingui();
  const clock = useClock();
  const clockText = clock.period ? `${clock.time} ${clock.period}` : clock.time;
  const current = ds.currentTemperature;
  const target = ds.targetTemperature;
  const boiler = boilerState(current, target);
  const progress = heatFraction(current, target);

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
        progress: heatFraction(ds.currentSteamTemperature, ds.targetSteamTemperature),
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
      progress,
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
    { glyph: 'power', label: t`Turn off`, onClick: onPowerOff },
  ];
  const gap = 64;
  const x0 = 240 - ((row.length - 1) * gap) / 2;

  return (
    <>
      {boiler === 'ready' ? (
        <ReadyWord y={80} size={SIZE.top} text={readyText} />
      ) : (
        <RiseLine y={80} current={current} target={target} />
      )}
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
          <GlyphButton size={25} {...r} />
        </StageAt>
      ))}
    </>
  );
}
