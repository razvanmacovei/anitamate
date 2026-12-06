import { useLingui } from '@lingui/react/macro';
import { Glyph, Numeral, StageAt, StageText, TextLink } from '../../ui/index.js';
import { Hero, SIZE, TargetLine } from './StageParts.jsx';
import { useClock } from './useClock.js';
import { OFF_TEMPERATURE } from './useStageState.js';

const round = v => (Number.isFinite(v) ? Math.round(v) : null);
const pad = n => String(n).padStart(2, '0');
const isoDay = d => `${d.getFullYear()}-${pad(d.getMonth() + 1)}-${pad(d.getDate())}`;

/**
 * Standby, the always-on clock (round 7, like the iPhone's Always-On display): the machine is
 * off, the panel keeps a dim clock on a darkened face (the Stage's `hm-stage--aod`) and redraws
 * it once a minute; nothing else moves. The clock is smaller and dimmer than a hero (96, cream at
 * half strength), the date small and quieter under it. The quiet glass power disc is the page's.
 */
export function StandbyWords({ heroRef }) {
  const { i18n } = useLingui();
  const { time, period, now } = useClock();
  const date = now.toLocaleDateString(i18n.locale || [], {
    weekday: 'short',
    day: 'numeric',
    month: 'short',
  });
  return (
    <>
      <StageText y={262} font='display' size={96} min={68} className='hm-aod__clock'>
        <span ref={heroRef} className='hm-hero'>
          <Numeral value={time} unit={period ?? undefined} unitScale={period ? 0.24 : undefined} />
        </span>
      </StageText>
      <StageText y={306} size={16} min={14} className='hm-aod__date'>
        <time dateTime={isoDay(now)}>{date}</time>
      </StageText>
    </>
  );
}

/**
 * Turning off (prototype SCR.shutdown): the heater is off and the boiler cools; under 50 degrees
 * the page goes back to the clock.
 */
export function ShutdownWords({ ds, heroRef }) {
  const { t } = useLingui();
  return (
    <>
      <StageText y={152} {...SIZE.name} className='text-cream'>
        {t`Turning off`}
      </StageText>
      <Hero value={round(ds.currentTemperature)} deg dim heroRef={heroRef} />
      <TargetLine y={316} target={OFF_TEMPERATURE} warming={false} />
    </>
  );
}

/** Waiting for the machine: a slowly turning hairline and one word. */
export function ConnectingWords({ connected, message }) {
  const { t } = useLingui();
  return (
    <>
      <StageAt x={240} y={218}>
        <svg className='hm-spinner' viewBox='0 0 64 64' aria-hidden='true' focusable='false'>
          <path d='M32 2a30 30 0 0 1 28.2 19.7' />
        </svg>
      </StageAt>
      <StageText y={308} {...SIZE.line} className='text-latte' role='status'>
        {connected && message ? message : t`Connecting`}
      </StageText>
    </>
  );
}

/**
 * A controller fault (prototype SCR.error): the honey alert, then either the boiler with "Too hot"
 * / "Cool enough", or one sentence saying what to do. The firmware only names temperature faults;
 * like the touch screen (ErrorScreen.cpp, TOO_HOT_FROM) the last reading tells a lost probe from
 * an overheated boiler.
 */
export function FaultWords({ fault, temperature }) {
  const { t } = useLingui();
  if (fault === 'hot') {
    const cool = Number(temperature) < 100;
    return (
      <>
        <StageAt x={240} y={120} className='text-honey'>
          <Glyph name='alert' size={30} strokeWidth={1.7} title={t`The boiler got too hot`} />
        </StageAt>
        <Hero value={round(temperature)} deg />
        <StageText
          y={316}
          {...SIZE.line}
          className={cool ? 'text-latte' : 'text-honey'}
          role='status'
        >
          {cool ? t`Cool enough` : t`Too hot`}
        </StageText>
        <StageAt x={240} y={394}>
          <TextLink href='/settings/system'>{t`System settings`}</TextLink>
        </StageAt>
      </>
    );
  }
  return (
    <>
      <StageAt x={240} y={200} className='text-honey'>
        <Glyph name='alert' size={42} strokeWidth={1.6} />
      </StageAt>
      <StageText y={290} {...SIZE.name} className='text-cream' role='alert'>
        {fault === 'sensor'
          ? t`Check the temperature sensor`
          : t`Turn the machine off and on again`}
      </StageText>
      <StageAt x={240} y={360}>
        <TextLink href='/settings/system'>{t`System settings`}</TextLink>
      </StageAt>
    </>
  );
}
