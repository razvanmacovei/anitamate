import { useEffect, useRef } from 'preact/hooks';
import { Trans, useLingui } from '@lingui/react/macro';
import {
  ActionCircle,
  Choice,
  formatFigure,
  Glyph,
  Instrument,
  Numeral,
  Pair,
  Ruler,
  Stepper,
  Tabs,
  TextLink,
  useMediaQuery,
} from '../../ui/index.js';
import { MODES } from './utils.js';
import { ProfilePicker } from './ProfilePicker.jsx';

const MODE_VALUE = { 1: 'brew', 2: 'steam', 3: 'water', 4: 'grind' };
const VALUE_MODE = { brew: 1, steam: 2, water: 3, grind: 4, flush: 1 };

const modeLabel = id => MODES.find(m => m.id === id)?.label ?? '';
const secondsOf = ms => Math.max(0, Math.floor((ms ?? 0) / 1000));
const fixed = v => (Number.isFinite(v) && v > 0 ? v : null);
// Targets are whole grams or seconds most of the time; keep one decimal when they are not.
const decimalsOf = v => (Number.isFinite(v) && Math.abs(v - Math.round(v)) > 0.05 ? 1 : 0);

/**
 * Phone: the mode words scroll sideways when they do not fit (Grind, longer languages), centred
 * when they do; the current word is kept in view.
 */
function ScrollRow({ value, children }) {
  const ref = useRef(null);
  useEffect(() => {
    const row = ref.current;
    const active = row?.querySelector('[data-active="true"]');
    if (!row || !active) return;
    const pad = 24;
    const r = active.getBoundingClientRect();
    const c = row.getBoundingClientRect();
    if (r.left < c.left + pad) row.scrollLeft += r.left - c.left - pad;
    else if (r.right > c.right - pad) row.scrollLeft += r.right - c.right + pad;
  }, [value]);
  return (
    <div
      ref={ref}
      className='-mx-gutter px-gutter [scrollbar-width:none] self-stretch overflow-x-auto [&::-webkit-scrollbar]:hidden'
    >
      {children}
    </div>
  );
}

/**
 * The words above the content: Brew, Steam, Water, Flush (and Grind when available). They change
 * the machine's mode, so arrow keys only move the focus; Enter or Space selects.
 */
function ModeWords({ ds, view, onChange, desk, narrow }) {
  const { t } = useLingui();
  const items = [];
  for (const m of ds.visibleModes) {
    if (m.id === 0) continue;
    items.push({ value: MODE_VALUE[m.id], label: m.label, disabled: !ds.systemReady });
    if (m.id === 3 || (m.id === 1 && !ds.visibleModes.some(v => v.id === 3))) {
      // Flush follows Water (or Brew on dual boilers): its own web mode (spec 0, 5.3).
      items.push({
        value: 'flush',
        label: t({ message: 'Flush', context: 'machine mode' }),
        disabled: !ds.systemReady,
      });
    }
  }
  const value = ds.mode === 0 ? null : ds.mode === 1 ? view : MODE_VALUE[ds.mode];
  const crowded = items.length > 4;
  const tabs = (
    <Tabs
      items={items}
      value={value}
      onChange={onChange}
      ariaLabel={t`Mode`}
      activation='manual'
      className={
        desk ? 'gap-[34px]' : `mx-auto w-max ${narrow ? 'gap-4' : crowded ? 'gap-5' : 'gap-7'}`
      }
      itemClassName={desk ? '' : narrow ? 'text-[15px]' : crowded ? 'text-[16px]' : 'text-[17px]'}
    />
  );
  return desk ? tabs : <ScrollRow value={value}>{tabs}</ScrollRow>;
}

/** Flush, the primary and Adjust (or minus, primary, plus): rings centred on one line. */
function ControlRow({ desk, p, s, left, primary, right }) {
  const offset = { marginTop: `${(p - s) / 2}px` };
  const slot = node => (
    <div className='flex justify-center' style={{ width: `${Math.max(s, desk ? 76 : 56)}px` }}>
      {node}
    </div>
  );
  return (
    <div
      className={`flex items-start justify-center ${desk ? 'gap-[26px]' : s < 44 ? 'gap-[6px]' : 'gap-[14px]'}`}
    >
      <div style={offset}>{slot(left)}</div>
      <div className='flex justify-center' style={{ minWidth: `${p}px` }}>
        {primary}
      </div>
      <div style={offset}>{slot(right)}</div>
    </div>
  );
}

/**
 * The live instrument (spec 5.3): both side arcs with their values at the top ends, and inside
 * them whatever the machine is doing: the target while idle, the live pair and ruler while
 * brewing, the yield when done, the steam or water target, the grind target, standby.
 */
export function MachinePanel({
  ds,
  desk,
  connected,
  view,
  setView,
  adjusting,
  setAdjusting,
  brewTargetDuration,
  facts,
  flushDuration,
  stats,
  systemState,
}) {
  const { t } = useLingui();
  // Phones under 380 px get a smaller dial so the arcs stay on screen (R 166 needs 356 px), and
  // under 350 px (320 px phones) a smaller one again so the arc-end values keep a margin.
  const narrow = useMediaQuery('(max-width: 379px)');
  const tiny = useMediaQuery('(max-width: 349px)');
  // Desktops from 1100 to 1319 px put the shot column beside a smaller dial (see Home).
  const midDesk = useMediaQuery('(min-width: 1100px) and (max-width: 1319px)');
  const radius = desk ? (midDesk ? 250 : 300) : tiny ? 134 : narrow ? 146 : 166;
  const p = ds.processInfo;
  const ready = connected && ds.systemReady;
  const standby = !ready || ds.mode === 0;
  const scale = !!ds.volumetricAvailable;
  const mode = ds.mode;
  const flushing = mode === 1 && (view === 'flush' || ds.isFlushing);
  const brewShot = mode === 1 && !flushing && !p?.u;
  const brewing = brewShot && ds.isActive;
  const brewDone = brewShot && ds.isFinished;

  const changeMode = value => {
    setAdjusting(false);
    if (value === 'flush' || value === 'brew') setView(value);
    else setView('brew');
    if (VALUE_MODE[value] !== mode) ds.changeMode(VALUE_MODE[value]);
  };

  // ── Arcs ─────────────────────────────────────────────────────────────────────────────
  const pressureLive = connected && mode === 1;
  let pressureSet = null;
  if (pressureLive && ds.isActive) pressureSet = fixed(ds.targetPressure);
  else if (pressureLive && !ds.isFinished && !flushing) pressureSet = facts.pressure;
  // A controller fault (spec 4.15): the failed sensor's arc shows the rust dashes, the other is
  // idle, and no reading is shown for it. The firmware only names temperature faults.
  const failed = connected && systemState === 'error';
  const temperatureFault = failed && /temperature/i.test(ds.systemMessage || '');
  // Same rule as the touch screen (ErrorScreen.cpp, TOO_HOT_FROM): the controller reports a lost
  // probe and an overheated boiler with one code, so the last reading tells them apart.
  const boilerTooHot = temperatureFault && Number(ds.currentTemperature) >= 125;
  const tempLive = connected && !failed;
  const left = {
    value: tempLive ? ds.currentTemperature : null,
    setpoint: tempLive ? fixed(ds.targetTemperature) : null,
    state: temperatureFault ? 'error' : tempLive ? 'ok' : 'idle',
  };
  // After a shot the pressure arc is empty: a leftover sliver would read as a glitch (spec 8).
  const right = {
    value: pressureLive && !ds.isFinished ? ds.currentPressure : null,
    setpoint: pressureSet,
    state: pressureLive ? 'ok' : 'idle',
  };
  const arcText = desk ? 'text-arc' : 'text-arc-sm';

  // ── Sizes ────────────────────────────────────────────────────────────────────────────
  const hero = desk ? 'text-hero' : narrow ? 'text-[60px]' : 'text-hero-sm';
  const pairSize = desk ? 'text-hero' : narrow ? 'text-[46px]' : 'text-pair-sm';
  const titleSize = desk ? 'text-[30px]' : 'text-[23px]';
  const lineCls = 'text-label text-roast';
  const figureLine = desk ? 'text-figure' : 'text-[22px]';
  const primarySize = desk ? 80 : narrow ? 56 : 64;
  const secondarySize = desk ? 56 : narrow ? 40 : 44;
  const rulerWidth = desk ? 300 : 180;
  const caption = (text, show = true) => (show ? text : undefined);

  const words = (
    <ModeWords
      ds={ds}
      view={flushing ? 'flush' : 'brew'}
      onChange={changeMode}
      desk={desk}
      narrow={narrow}
    />
  );

  const tempSteppers = (
    <Stepper
      value={fixed(ds.targetTemperature)}
      unit='°C'
      onDecrement={ds.lowerTemp}
      onIncrement={ds.raiseTemp}
      decrementLabel={t`Lower the temperature`}
      incrementLabel={t`Raise the temperature`}
      size={desk ? 34 : 26}
      minWidth={desk ? 120 : 92}
      disabled={!ready}
    />
  );
  const minus = (onClick, label, disabled = false) => (
    <ActionCircle
      glyph='minus'
      kind='secondary'
      size={secondarySize}
      ariaLabel={label}
      onClick={onClick}
      disabled={disabled}
    />
  );
  const plus = (onClick, label, disabled = false) => (
    <ActionCircle
      glyph='plus'
      kind='secondary'
      size={secondarySize}
      ariaLabel={label}
      onClick={onClick}
      disabled={disabled}
    />
  );

  let body;
  if (standby) {
    // ── Standby, waiting for the controller, a fault, or not connected ─────────────────
    if (failed) {
      body = (
        <>
          <Glyph
            name='bang'
            size={desk ? 32 : 28}
            className={`text-rust ${desk ? 'mb-3' : 'mb-2'}`}
          />
          <div
            className={`font-display text-ink leading-[1.2] text-balance ${titleSize} ${desk ? 'max-w-[380px]' : 'max-w-[250px]'}`}
          >
            {boilerTooHot
              ? t`The boiler got too hot`
              : temperatureFault
                ? t`The temperature sensor stopped responding`
                : t`The machine stopped`}
          </div>
          <p className={`${lineCls} ${desk ? 'mt-3' : 'mt-2'} max-w-[280px] text-balance`}>
            {boilerTooHot
              ? t`The heater is off. Let the machine cool down, then turn it off and on again.`
              : temperatureFault
                ? t`The heater is off, so nothing can overheat. Check the probe cable, then turn the machine off and on again.`
                : t`Turn the machine off and on again.`}
          </p>
          <TextLink href='/settings/system' className={desk ? 'mt-6' : 'mt-4'}>
            {t`System settings`}
          </TextLink>
        </>
      );
    } else {
      body = (
        <>
          <div className={`font-display text-ink leading-[1.2] ${titleSize}`}>
            {!connected ? t`Not connected` : modeLabel(0)}
          </div>
          <p className={`${lineCls} mt-2 max-w-[260px]`}>
            {ds.systemMessage || t`Machine is ready, wake up to use`}
          </p>
          <div className={desk ? 'mt-10' : 'mt-7'}>
            <ActionCircle
              glyph='power'
              size={primarySize}
              label={t`Wake`}
              disabled={!ready}
              onClick={() => ds.changeMode(1)}
            />
          </div>
        </>
      );
    }
  } else if (flushing) {
    // ── Flush (a web mode of its own; the machine stays in Brew) ──────────────────────
    const running = ds.isFlushing;
    const seconds = running ? secondsOf(p?.u ? p.e : 0) : flushDuration;
    body = (
      <>
        <p className={lineCls}>
          {running
            ? t`Flushing`
            : flushDuration === 0
              ? t`Runs until you stop it`
              : t`Rinses the group head`}
        </p>
        {Number.isFinite(seconds) && (running || seconds > 0) ? (
          <Numeral
            value={seconds}
            unit='s'
            className={`${hero} text-ink ${desk ? 'mt-8' : 'mt-5'}`}
          />
        ) : (
          <div className={desk ? 'h-[92px]' : 'h-[76px]'} />
        )}
        <div className={desk ? 'mt-14' : 'mt-8'}>
          <ActionCircle
            glyph={running ? 'stop' : 'flush'}
            size={primarySize}
            label={running ? t`Stop` : t({ message: 'Flush', context: 'action' })}
            disabled={!ready}
            onClick={() => {
              if (!running) {
                ds.startFlush();
                return;
              }
              ds.stopFlush();
              ds.deactivate();
            }}
          />
        </div>
      </>
    );
  } else if (mode === 1) {
    // ── Brew ──────────────────────────────────────────────────────────────────────────
    const weightTarget = fixed(ds.targetWeight);
    const timeTarget = fixed(brewTargetDuration);
    const byWeight = !!ds.brewTarget && weightTarget !== null;
    const elapsed = secondsOf(p?.e);
    const weight = Number.isFinite(ds.currentWeight) ? ds.currentWeight : 0;
    const name = (
      <ProfilePicker
        name={ds.selectedProfile}
        selectedId={ds.selectedProfileId}
        desk={desk}
        enabled={!brewing && !brewDone && !adjusting}
        className={desk ? 'max-w-[300px]' : narrow ? 'max-w-[200px]' : 'max-w-[240px]'}
      />
    );

    if (brewing) {
      const progress = byWeight
        ? weight / weightTarget
        : timeTarget
          ? (p?.e ?? 0) / 1000 / timeTarget
          : 0;
      const phase = p?.l || (p?.s === 'brew' ? t`Infusion` : t`Preinfusion`);
      const pressureText =
        fixed(ds.targetPressure) === null ? null : formatFigure(ds.targetPressure, 0);
      const weightText = weight.toFixed(1);
      body = (
        <>
          {name}
          <p className={`${lineCls} mt-2`}>
            {pressureText !== null ? t`${phase}, ${pressureText} bar` : phase}
          </p>
          {scale ? (
            <Pair
              className={`${pairSize} text-ink mt-6`}
              items={[
                { value: elapsed, unit: 's' },
                { value: weight, decimals: 1, unit: 'g' },
              ]}
            />
          ) : (
            <Numeral value={elapsed} unit='s' className={`${hero} text-ink mt-6`} />
          )}
          {(byWeight || timeTarget) && (
            <Ruler
              className={desk ? 'mt-8' : 'mt-5'}
              value={progress}
              width={rulerWidth}
              phase={byWeight ? null : facts.boundary}
              label={
                <Numeral
                  value={byWeight ? weightTarget : timeTarget}
                  decimals={decimalsOf(byWeight ? weightTarget : timeTarget)}
                  unit={byWeight ? 'g' : 's'}
                  className={desk ? 'text-figure' : 'text-figure-sm'}
                />
              }
              ariaLabel={
                byWeight ? t`${weightText} of ${weightTarget} g` : t`${elapsed} of ${timeTarget} s`
              }
            />
          )}
          <div className={desk ? 'mt-9' : 'mt-5'}>
            <ActionCircle glyph='stop' size={primarySize} label={t`Stop`} onClick={ds.deactivate} />
          </div>
        </>
      );
    } else if (brewDone) {
      const peak = stats?.maxPressure ? stats.maxPressure.toFixed(1) : null;
      const flow = stats?.avgFlow ? stats.avgFlow.toFixed(1) : null;
      const parts = [t`In ${elapsed} s`];
      if (peak) parts.push(t`peak ${peak} bar`);
      if (flow) parts.push(t`average flow ${flow} ml/s`);
      body = (
        <>
          {name}
          <p className={`${lineCls} mt-2`}>{t`Done`}</p>
          {scale && weight > 0 ? (
            <Numeral value={weight} decimals={1} unit='g' className={`${hero} text-ink mt-6`} />
          ) : (
            <Numeral value={elapsed} unit='s' className={`${hero} text-ink mt-6`} />
          )}
          <p className={`${lineCls} mt-4 ${desk ? 'max-w-[360px]' : 'max-w-[240px]'}`}>
            {`${parts.join(', ')}.`}
          </p>
          <div className={desk ? 'mt-8' : 'mt-5'}>
            <ActionCircle
              glyph='check'
              size={primarySize}
              label={t({ message: 'Finish', context: 'process action' })}
              onClick={ds.clear}
            />
          </div>
        </>
      );
    } else if (adjusting) {
      body = (
        <>
          {name}
          <div className={`flex flex-col items-center ${desk ? 'mt-8 gap-5' : 'mt-4 gap-3'}`}>
            {tempSteppers}
            <Stepper
              value={byWeight ? weightTarget : timeTarget}
              decimals={decimalsOf(byWeight ? weightTarget : timeTarget)}
              unit={byWeight ? 'g' : 's'}
              onDecrement={ds.lowerTarget}
              onIncrement={ds.raiseTarget}
              decrementLabel={byWeight ? t`Lower the target weight` : t`Shorten the shot`}
              incrementLabel={byWeight ? t`Raise the target weight` : t`Lengthen the shot`}
              size={desk ? 34 : 26}
              minWidth={desk ? 120 : 92}
            />
          </div>
          <div className={desk ? 'mt-9' : 'mt-4'}>
            <ActionCircle
              glyph='check'
              size={primarySize}
              label={t`Done`}
              onClick={() => setAdjusting(false)}
            />
          </div>
        </>
      );
    } else {
      const heroValue = byWeight ? weightTarget : timeTarget;
      const temperature = fixed(ds.targetTemperature);
      const timeFigure = (
        <Numeral
          value={timeTarget}
          decimals={decimalsOf(timeTarget)}
          unit='s'
          className={`${figureLine} text-roast`}
        />
      );
      const tempFigure = (
        <Numeral value={temperature} unit='°C' className={`${figureLine} text-roast`} />
      );
      body = (
        <>
          {name}
          <Numeral
            value={heroValue}
            decimals={decimalsOf(heroValue)}
            unit={byWeight ? 'g' : 's'}
            className={`${hero} text-ink ${desk ? 'mt-7' : 'mt-4'}`}
          />
          <p className={`${lineCls} mt-3 flex items-baseline justify-center gap-[0.35em]`}>
            {byWeight && timeTarget !== null ? (
              <Trans>
                {timeFigure} at {tempFigure}
              </Trans>
            ) : (
              tempFigure
            )}
          </p>
          <div className={desk ? 'mt-10' : 'mt-3'}>
            <ControlRow
              desk={desk}
              p={primarySize}
              s={secondarySize}
              left={
                <ActionCircle
                  glyph='flush'
                  kind='secondary'
                  size={secondarySize}
                  label={caption(t({ message: 'Flush', context: 'action' }), desk)}
                  ariaLabel={t`Flush water`}
                  onClick={ds.startFlush}
                />
              }
              primary={
                <ActionCircle
                  glyph='play'
                  size={primarySize}
                  ariaLabel={t({ message: 'Start', context: 'process action' })}
                  onClick={ds.activate}
                />
              }
              right={
                <ActionCircle
                  glyph='adjust'
                  kind='secondary'
                  size={secondarySize}
                  label={caption(t`Adjust`, desk)}
                  ariaLabel={t`Adjust the targets`}
                  onClick={() => setAdjusting(true)}
                />
              }
            />
          </div>
        </>
      );
    }
  } else if (mode === 2 || mode === 3) {
    // ── Steam and hot water: the boiler target with minus and plus ─────────────────────
    const water = mode === 3;
    const primary = water ? (
      <ActionCircle
        glyph={ds.isActive ? 'stop' : ds.isFinished ? 'check' : 'play'}
        size={primarySize}
        label={
          ds.isActive
            ? t`Stop`
            : ds.isFinished
              ? t({ message: 'Finish', context: 'process action' })
              : t`Pour`
        }
        onClick={ds.isActive ? ds.deactivate : ds.isFinished ? ds.clear : ds.activate}
      />
    ) : (
      <span className={`${lineCls} block max-w-[128px] pt-5 leading-tight`}>
        {t`Use the steam knob`}
      </span>
    );
    body = (
      <>
        <Numeral
          value={fixed(ds.targetTemperature)}
          unit='°C'
          className={`${hero} text-ink ${desk ? 'mt-12' : 'mt-9'}`}
        />
        <div className={desk ? 'mt-16' : 'mt-10'}>
          <ControlRow
            desk={desk}
            p={primarySize}
            s={secondarySize}
            left={minus(ds.lowerTemp, t`Lower the temperature`)}
            primary={primary}
            right={plus(ds.raiseTemp, t`Raise the temperature`)}
          />
        </div>
      </>
    );
  } else if (mode === 4) {
    // ── Grind ─────────────────────────────────────────────────────────────────────────
    const byWeight = ds.grindTarget === 1 && scale;
    const grinding = ds.isActive;
    const volumetric = p?.tt === 'volumetric';
    const target = byWeight ? ds.grindTargetVolume : Math.round(ds.grindTargetDuration / 1000);
    body = (
      <>
        {scale ? (
          <Choice
            ariaLabel={t`Grind by`}
            value={byWeight ? 1 : 0}
            onChange={ds.changeTarget}
            className='gap-[22px]'
            items={[
              { value: 1, label: t`By weight`, disabled: grinding },
              { value: 0, label: t`By time`, disabled: grinding },
            ]}
          />
        ) : (
          <p className={lineCls}>{t`By time`}</p>
        )}
        {grinding || ds.isFinished ? (
          <Numeral
            value={volumetric ? (p?.pp ?? 0) : secondsOf(p?.pp)}
            decimals={volumetric ? 1 : 0}
            unit={volumetric ? 'g' : 's'}
            className={`${hero} text-ink ${desk ? 'mt-7' : 'mt-5'}`}
          />
        ) : (
          <Numeral
            value={target}
            decimals={byWeight ? 1 : 0}
            unit={byWeight ? 'g' : 's'}
            className={`${hero} text-ink ${desk ? 'mt-7' : 'mt-5'}`}
          />
        )}
        {grinding && p?.pt > 0 && (
          <Ruler
            className='mt-6'
            value={(p.pp ?? 0) / p.pt}
            width={rulerWidth}
            ariaLabel={t`Grinding progress`}
          />
        )}
        <div className={grinding ? (desk ? 'mt-8' : 'mt-5') : desk ? 'mt-14' : 'mt-9'}>
          <ControlRow
            desk={desk}
            p={primarySize}
            s={secondarySize}
            left={minus(ds.lowerTarget, t`Lower the grind target`, grinding)}
            primary={
              <ActionCircle
                glyph={grinding ? 'stop' : ds.isFinished ? 'check' : 'play'}
                size={primarySize}
                label={caption(
                  grinding ? t`Stop` : t({ message: 'Finish', context: 'process action' }),
                  grinding || ds.isFinished,
                )}
                ariaLabel={t`Start grinding`}
                onClick={grinding ? ds.deactivate : ds.isFinished ? ds.clear : ds.activate}
              />
            }
            right={plus(ds.raiseTarget, t`Raise the grind target`, grinding)}
          />
        </div>
      </>
    );
  }

  return (
    <div className='flex flex-col items-center'>
      {!desk && words}
      <div className={desk ? '' : '-mx-gutter mt-6 flex justify-center self-stretch'}>
        <Instrument
          radius={radius}
          left={left}
          right={right}
          leftValue={
            failed ? null : (
              <Numeral value={left.value} decimals={1} unit='°C' className={arcText} />
            )
          }
          rightValue={
            <Numeral
              value={connected ? ds.currentPressure : null}
              decimals={1}
              unit='bar'
              className={arcText}
            />
          }
          contentClassName={`[&>*]:shrink-0 ${desk ? 'pt-[38px]' : 'pt-[26px]'}`}
        >
          {desk && <div className='mb-7'>{words}</div>}
          {body}
        </Instrument>
      </div>
    </div>
  );
}
