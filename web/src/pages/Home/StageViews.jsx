import { useLingui } from '@lingui/react/macro';
import { GlyphButton, Pair, StageAt, StageText, useIsPhone } from '../../ui/index.js';
// Chart.js lives in this lazy page chunk only (ui/README rule 10).
import { RecorderChart } from '../../ui/RecorderChart.jsx';
import { ProfilePicker } from './ProfilePicker.jsx';
import { temperatureRange } from './format.js';
import { Dot, Hero, InlineGlyph, ReadyWord, RiseLine, SIZE, TargetLine } from './StageParts.jsx';
import { fmtElapsed } from './utils.js';

const round = v => (Number.isFinite(v) ? Math.round(v) : null);
const fixed = v => (Number.isFinite(v) && v > 0 ? v : null);
const secondsOf = ms => Math.max(0, Math.floor((ms ?? 0) / 1000));
// Targets are whole grams or seconds most of the time; keep one decimal when they are not.
const decimalsOf = v => (Number.isFinite(v) && Math.abs(v - Math.round(v)) > 0.05 ? 1 : 0);
const ZONE_TONE = { short: 'latte', fast: 'latte', good: 'sage', slow: 'coral' };

/**
 * The top line (80): empty unless something is worth a glance. A short message ("Ready at 93°",
 * "Saved"), else the first warning in honey with the alert glyph, else whatever the view passes
 * (nothing on the web's ready screen: the last shot is the section right under the Stage).
 */
export function TopLine({ message, warning, warnings = [], children }) {
  if (message)
    return (
      <StageText y={80} {...SIZE.top} className='text-latte' role='status'>
        {message}
      </StageText>
    );
  if (warning)
    return (
      <StageText y={80} {...SIZE.top} className='text-honey' role='status'>
        <span className='hm-inline' title={warnings.join(', ')}>
          <InlineGlyph name='alert' strokeWidth={1.6} />
          {warning}
        </span>
      </StageText>
    );
  return children ?? null;
}

/**
 * "36 g" under the hero (prototype yieldLine): the target, a tap opens Adjust. While something
 * sits on the scale it shows the live weight in cream; on the hardware scale a tap tares it.
 * Without a weight target the line is the time target.
 */
function YieldLine({ ds, onAdjust, onTare, canTare }) {
  const { t } = useLingui();
  const weight = Number(ds.currentWeight);
  const scale = !!ds.volumetricAvailable;
  const live = scale && weight > 0.3;
  const weightTarget = fixed(ds.targetWeight);
  const timeTarget = fixed(ds.brewTargetDuration);
  const byWeight = !!ds.brewTarget && weightTarget !== null;
  let text;
  let label;
  if (live) {
    text = `${weight.toFixed(1)} g`;
    label = canTare ? t`${text} on the scale, tare` : t`${text} on the scale, adjust the targets`;
  } else if (byWeight) {
    text = `${weightTarget.toFixed(decimalsOf(weightTarget))} g`;
    label = t`Target ${text}, adjust the targets`;
  } else if (timeTarget !== null) {
    text = `${timeTarget.toFixed(decimalsOf(timeTarget))} s`;
    label = t`Target ${text}, adjust the targets`;
  }
  if (!text)
    return (
      <StageAt x={240} y={310}>
        <GlyphButton glyph='adjust' size={22} label={t`Adjust the targets`} onClick={onAdjust} />
      </StageAt>
    );
  return (
    <StageText y={316} {...SIZE.line} className={live ? 'text-cream' : 'text-latte'}>
      <button
        type='button'
        className='hm-wordbtn'
        aria-label={label}
        onClick={live && canTare ? onTare : onAdjust}
      >
        {text}
      </button>
    </StageText>
  );
}

/**
 * The coffee screen (prototype SCR.brew): heating, ready, between coffees, cooling. One name, one
 * number, one line. The number is the live boiler at 72 % while it travels and turns cream on
 * arrival: the ready moment.
 */
export function BrewWords({
  ds,
  boiler,
  message,
  warning,
  warnings,
  heroRef,
  slide,
  onAdjust,
  onTare,
  canTare,
}) {
  const ready = boiler === 'ready';
  const target = round(ds.targetTemperature);
  return (
    <>
      <TopLine message={message} warning={warning} warnings={warnings} />
      <div className={`hm-slide ${slide ? `hm-slide--${slide.dir}` : ''}`} key={slide?.key}>
        <StageText y={152} {...SIZE.name} className='text-cream'>
          <ProfilePicker name={ds.selectedProfile} selectedId={ds.selectedProfileId} enabled />
        </StageText>
        <Hero
          value={ready ? target : round(ds.currentTemperature)}
          deg
          dim={!ready}
          heroRef={heroRef}
        />
      </div>
      {ready ? (
        <YieldLine ds={ds} onAdjust={onAdjust} onTare={onTare} canTare={canTare} />
      ) : (
        <TargetLine y={316} target={target} warming={boiler !== 'cooling'} />
      )}
    </>
  );
}

/** The live pair at 328: "27 s | 31.0 g". Seconds sage inside the window, coral after it. */
function ShotPair({ seconds, grams, estimated, zone, pairRef }) {
  const items = [{ value: seconds, unit: 's', className: zone ? `text-${ZONE_TONE[zone]}` : '' }];
  if (grams !== null)
    items.push({
      value: estimated ? `~${Math.round(grams)}` : grams,
      decimals: 1,
      unit: 'g',
    });
  return (
    <StageText y={328} font='display' {...SIZE.pair} className='text-cream'>
      <span ref={pairRef}>
        <Pair items={items} />
      </span>
    </StageText>
  );
}

function shotFigures(ds, p) {
  const seconds = secondsOf(p?.e);
  const scale = !!ds.volumetricAvailable;
  const weight = Number(ds.currentWeight);
  const volume = Number(ds.currentCoffeeVolume);
  let grams = null;
  let estimated = false;
  if (scale) grams = Number.isFinite(weight) ? Math.max(0, weight) : 0;
  else if (volume > 0) {
    grams = volume;
    estimated = true;
  }
  return { seconds, grams, estimated };
}

/** The live chart in place of the Bloom (the panel's second page), a tap swaps back. */
function StageChart({ live, target, onToggle }) {
  const { t } = useLingui();
  const phone = useIsPhone();
  if (!live) return null;
  return (
    <StageAt x={240} y={phone ? 172 : 178} className='hm-stage-chart'>
      <button
        type='button'
        className='hm-stage-chart__btn'
        aria-label={t`Hide the chart`}
        aria-pressed='true'
        onClick={onToggle}
      >
        <RecorderChart
          samples={live.samples}
          phases={live.phases}
          size='compact'
          height={phone ? 64 : 104}
          show={{ pressure: true, weight: true, temperature: true, flow: false }}
          temperatureRange={temperatureRange(target)}
          duration={Math.max(30, Math.ceil((live.elapsed / 1000 + 4) / 10) * 10)}
          live={live.active}
          ariaLabel={t`Live chart of this shot`}
        />
      </button>
    </StageAt>
  );
}

/** A clear circle over the Bloom: a tap shows the live chart. */
function ChartToggle({ onToggle }) {
  const { t } = useLingui();
  return (
    <StageAt x={240} y={200}>
      <button
        type='button'
        className='hm-bloom-btn'
        aria-label={t`Show the chart`}
        aria-pressed='false'
        onClick={onToggle}
      />
    </StageAt>
  );
}

/**
 * Brewing (prototype SCR.brewing): the phase word, the Bloom, "27 s | 31.0 g". The Stage itself
 * is the progress bar for assistive technology.
 */
export function BrewingWords({ ds, zone, chart, live, onToggleChart, pairRef, wordRef }) {
  const { t } = useLingui();
  const p = ds.processInfo;
  const phase = p?.l || (p?.s === 'brew' ? t`Infusion` : t`Preinfusion`);
  const figures = shotFigures(ds, p);
  return (
    <>
      <StageText y={72} {...SIZE.top} className='text-latte' aria-live='polite'>
        <span ref={wordRef}>{phase}</span>
      </StageText>
      {chart ? (
        <StageChart live={live} target={ds.targetTemperature} onToggle={onToggleChart} />
      ) : (
        <ChartToggle onToggle={onToggleChart} />
      )}
      <ShotPair {...figures} zone={zone} pairRef={pairRef} />
    </>
  );
}

/**
 * Done (prototype SCR.done): the verdict on the top line (a dot and one word; "Done" without a
 * target time), the pair frozen. While the shot pulled the boiler down, where it is and where it
 * is going sits above the verdict until ▶ is back. A tap anywhere else finishes.
 */
export function DoneWords({
  ds,
  zone,
  boiler,
  message,
  chart,
  live,
  onToggleChart,
  onFinish,
  pairRef,
  wordRef,
}) {
  const { t } = useLingui();
  const figures = shotFigures(ds, ds.processInfo);
  const word = {
    short: t`Short`,
    fast: t`Fast`,
    good: t`Good`,
    slow: t`Slow`,
  }[zone];
  return (
    <>
      <button type='button' className='hm-finish' aria-label={t`Finish`} onClick={onFinish} />
      {boiler === 'warming' && (
        <RiseLine
          y={46}
          current={ds.currentTemperature}
          target={ds.targetTemperature}
          size={{ size: 16, min: 14 }}
        />
      )}
      {message ? (
        <StageText y={72} {...SIZE.top} className='text-latte' role='status'>
          {message}
        </StageText>
      ) : (
        <StageText y={72} {...SIZE.top} className='text-cream'>
          <span className='hm-inline' ref={wordRef}>
            <Dot tone={zone ? ZONE_TONE[zone] : 'latte'} />
            {word ?? t`Done`}
          </span>
        </StageText>
      )}
      {chart ? (
        <StageChart live={live} target={ds.targetTemperature} onToggle={onToggleChart} />
      ) : (
        <ChartToggle onToggle={onToggleChart} />
      )}
      <ShotPair {...figures} zone={zone} pairRef={pairRef} />
    </>
  );
}

/**
 * Adjust (prototype SCR.adjust): the words Temp / Dose / Yield or Time at 152, only those the
 * firmware can change; the value as the hero; − + at the sides (drawn by the Stage).
 */
export function AdjustWords({ fields, field, onField, value, heroRef }) {
  const { t } = useLingui();
  return (
    <>
      <StageText y={152} size={18} min={16} className='text-latte'>
        <span className='hm-words' role='radiogroup' aria-label={t`Adjust`}>
          {fields.map(f => (
            <button
              key={f.id}
              type='button'
              role='radio'
              aria-checked={f.id === field ? 'true' : 'false'}
              className={`hm-word ${f.id === field ? 'hm-word--on' : ''}`}
              onClick={() => onField(f.id)}
            >
              {f.label}
            </button>
          ))}
        </span>
      </StageText>
      <Hero
        value={value.value}
        decimals={value.decimals ?? 0}
        unit={value.unit}
        deg={!value.unit}
        heroRef={heroRef}
      />
    </>
  );
}

/**
 * Steam and Water at rest (prototype boilerHero): the word, the live boiler (72 % while it
 * travels, cream from the ready moment) and where it is going, then "• Ready".
 */
export function BoilerWords({ word, ds, boiler, message, warning, warnings, heroRef }) {
  const { t } = useLingui();
  const ready = boiler === 'ready';
  const target = round(ds.targetTemperature);
  return (
    <>
      <TopLine message={message} warning={warning} warnings={warnings} />
      <StageText y={152} {...SIZE.name} className='text-cream'>
        {word}
      </StageText>
      <Hero
        value={ready ? target : round(ds.currentTemperature)}
        deg
        dim={!ready}
        heroRef={heroRef}
      />
      {ready ? (
        <ReadyWord y={316} text={t`Ready`} />
      ) : (
        <TargetLine y={316} target={target} warming={boiler !== 'cooling'} />
      )}
    </>
  );
}

/** Hot water pouring (prototype SCR.water, on): the elapsed time, the water temperature. */
export function PouringWords({ word, ds, heroRef }) {
  return (
    <>
      <StageText y={152} {...SIZE.name} className='text-cream'>
        {word}
      </StageText>
      <Hero value={fmtElapsed(ds.processInfo?.e)} heroRef={heroRef} />
      <StageText y={316} {...SIZE.line} className='text-latte'>
        {round(ds.targetTemperature)}°
      </StageText>
    </>
  );
}

/** Grind (prototype SCR.grind): the target or the live value, Weight / Time with a scale. */
export function GrindWords({ ds, word, heroRef }) {
  const { t } = useLingui();
  const p = ds.processInfo;
  const scale = !!ds.volumetricAvailable;
  const byWeight = ds.grindTarget === 1 && scale;
  const running = ds.isActive || ds.isFinished;
  const volumetric = p?.tt === 'volumetric';
  let value;
  if (running)
    value = volumetric
      ? { value: p?.pp ?? 0, decimals: 1, unit: 'g' }
      : { value: secondsOf(p?.pp), unit: 's' };
  else
    value = byWeight
      ? { value: ds.grindTargetVolume, decimals: 1, unit: 'g' }
      : { value: Math.round((ds.grindTargetDuration ?? 0) / 1000), unit: 's' };
  return (
    <>
      <StageText y={152} {...SIZE.name} className='text-cream'>
        {word}
      </StageText>
      <Hero {...value} heroRef={heroRef} />
      {scale && (
        <StageText y={316} size={18} min={16} className='text-latte'>
          <span className='hm-words' role='radiogroup' aria-label={t`Grind by`}>
            {[
              { v: 1, label: t`Weight` },
              { v: 0, label: t`Time` },
            ].map(o => (
              <button
                key={o.v}
                type='button'
                role='radio'
                aria-checked={(byWeight ? 1 : 0) === o.v ? 'true' : 'false'}
                disabled={ds.isActive}
                className={`hm-word ${(byWeight ? 1 : 0) === o.v ? 'hm-word--on' : ''}`}
                onClick={() => ds.changeTarget(o.v)}
              >
                {o.label}
              </button>
            ))}
          </span>
        </StageText>
      )}
    </>
  );
}

/** Flush (prototype SCR.flush): the seconds left (or running, for a hold flush). */
export function FlushWords({ ds, flushDuration, heroRef }) {
  const { t } = useLingui();
  const p = ds.processInfo;
  const running = !!p?.u && ds.isActive;
  const elapsed = running ? (p.e ?? 0) / 1000 : 0;
  const seconds =
    flushDuration > 0 ? Math.max(0, Math.ceil(flushDuration - elapsed)) : Math.floor(elapsed);
  return (
    <>
      <StageText y={152} {...SIZE.name} className='text-cream'>
        {t({ message: 'Flush', context: 'machine mode' })}
      </StageText>
      <Hero value={seconds} unit='s' heroRef={heroRef} />
    </>
  );
}
