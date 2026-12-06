import { useContext, useEffect, useRef, useState } from 'preact/hooks';
import { useLingui } from '@lingui/react/macro';
import { ApiServiceContext } from '../../services/ApiService.js';
import { useProfileList } from '../../services/hooks.js';
import { activeWarnings } from '../../utils/warnings.js';
import { Bloom, Disc, Stage, StageDisc, StageSides, StageSwap } from '../../ui/index.js';
import { ARC_SCALE, boilerArc } from './boilerArc.js';
import { heatOpenness, shotZone } from './format.js';
import { ModeMenu } from './ModeMenu.jsx';
import { Handle } from './StageParts.jsx';
import {
  AdjustWords,
  BoilerWords,
  BrewingWords,
  BrewWords,
  DoneWords,
  FlushWords,
  GrindWords,
  PouringWords,
} from './StageViews.jsx';
import { ConnectingWords, FaultWords, StandbyWords } from './StandbyView.jsx';
import { useStageState } from './useStageState.js';
import { modeLabel } from './utils.js';
import { weightArc } from './weightArc.js';

const fixed = v => (Number.isFinite(v) && v > 0 ? v : null);
const round = v => (Number.isFinite(v) ? Math.round(v) : null);
const clamp = v => Math.max(0, Math.min(1, v));
// Screens without the boiler arc: the machine is off (the always-on clock), not there yet, or
// faulted (the fault draws its own). Every other screen has it, the menu included (round 7).
const WITHOUT_ARCS = new Set(['connecting', 'fault', 'standby']);
// A short tap on the menu's power glyph says "Hold to turn off" for this long (round 8).
const POWER_HINT_MS = 2000;

/** The shot's progress toward its target: grams of the target weight, else seconds of the time. */
function shotProgress(ds) {
  const weightTarget = fixed(ds.targetWeight);
  const timeTarget = fixed(ds.brewTargetDuration);
  const byWeight = !!ds.brewTarget && weightTarget !== null && !!ds.volumetricAvailable;
  if (byWeight) return clamp((Number(ds.currentWeight) || 0) / weightTarget);
  if (timeTarget) return clamp((ds.processInfo?.e ?? 0) / 1000 / timeTarget);
  return 0;
}

/** The favourites the ‹ › on the ready screen cycle through (req:profiles:select). */
function useFavouriteCycle(selectedId) {
  const apiService = useContext(ApiServiceContext);
  const { profiles } = useProfileList();
  const [slide, setSlide] = useState(null);
  const favourites = profiles.filter(p => p.favorite);
  if (favourites.length < 2) return { can: false, slide };
  const step = dir => {
    const i = favourites.findIndex(p => p.id === selectedId);
    const n = favourites.length;
    const next = favourites[i < 0 ? (dir > 0 ? 0 : n - 1) : (i + dir + n) % n];
    if (!next || next.id === selectedId) return;
    setSlide({ dir: dir > 0 ? 'next' : 'prev', key: next.id });
    apiService?.request({ tp: 'req:profiles:select', id: next.id }).catch(() => {});
  };
  return { can: true, slide, step };
}

/**
 * The machine as the panel shows it (plan 7.1, prototype round 6), scaled for the browser: one
 * Stage with the Bloom, the side arcs, the words of the current screen and the disc. Every write
 * is one the dashboard already sent (useDashboardState, req:profiles:select, req:scale:tare,
 * req:smart-dose:adjust).
 */
export function MachineStage({ ds, connected, systemState, scaleSource, flushDuration, live }) {
  const { t } = useLingui();
  const apiService = useContext(ApiServiceContext);
  const st = useStageState({ ds, connected, systemState });
  const heroRef = useRef(null);
  const pairRef = useRef(null);
  const wordRef = useRef(null);
  const favourites = useFavouriteCycle(ds.selectedProfileId);
  const { view, boiler } = st;
  const p = ds.processInfo;
  const target = round(ds.targetTemperature);
  const ready = boiler === 'ready';

  // Escape steps back: the chart to the Bloom, Adjust and the menu to the mode's screen.
  useEffect(() => {
    const onKey = e => {
      if (e.key !== 'Escape' || e.defaultPrevented) return;
      if (document.querySelector('[role="dialog"]')) return;
      if (st.chart) st.toggleChart();
      else if (view === 'menu') st.closeMenu();
      else if (view === 'adjust') st.closeAdjust();
    };
    document.addEventListener('keydown', onKey);
    return () => document.removeEventListener('keydown', onKey);
  });

  // ── Warnings on the top line ─────────────────────────────────────────────────────────────
  const warnings = activeWarnings(ds.warnings).map(w => w.label);
  if (ds.hasSteamLevel && ds.steamBoilerLow === true) warnings.push(t`Steam boiler low`);
  const warning = warnings[0] ?? null;

  // ── The disc's actions ───────────────────────────────────────────────────────────────────
  // Round 9: while the boiler is not ready the disc is glass with a dimmed play glyph, a Start
  // that is plainly not available yet. It starts nothing: a tap only says "Ready at 93°". How
  // far from coffee reads on the left arc, against its tick.
  const hint = () => st.say(t`Ready at ${target}°`);
  const heating = (
    <Disc
      kind='glass'
      glyph='play'
      aria-disabled='true'
      label={t`Heating, ready at ${target}°`}
      onClick={hint}
    />
  );
  const powerOn = () => {
    st.openMenu();
    ds.changeMode(1);
  };

  // ── Adjust ───────────────────────────────────────────────────────────────────────────────
  const dose = ds.smartDose;
  const weightTarget = fixed(ds.targetWeight);
  const byWeight = !!ds.brewTarget && weightTarget !== null;
  const adjustDose = direction =>
    apiService?.request({ tp: 'req:smart-dose:adjust', direction }).catch(() => {});
  const fields = [
    {
      id: 'temp',
      label: t`Temp`,
      value: { value: target },
      dec: ds.lowerTemp,
      inc: ds.raiseTemp,
      decLabel: t`Lower the temperature`,
      incLabel: t`Raise the temperature`,
    },
    ...(dose?.enabled
      ? [
          {
            id: 'dose',
            label: t`Dose`,
            value: { value: dose.doseIn > 0 ? dose.doseIn : null, decimals: 1, unit: 'g' },
            dec: () => adjustDose(-1),
            inc: () => adjustDose(1),
            disabled: !dose.adjustable,
            decLabel: t`Lower the dose by half a gram`,
            incLabel: t`Raise the dose by half a gram`,
          },
        ]
      : []),
    byWeight
      ? {
          id: 'yield',
          label: t`Yield`,
          value: { value: weightTarget, decimals: weightTarget % 1 ? 1 : 0, unit: 'g' },
          dec: ds.lowerTarget,
          inc: ds.raiseTarget,
          decLabel: t`Lower the target weight`,
          incLabel: t`Raise the target weight`,
        }
      : {
          id: 'time',
          label: t`Time`,
          value: { value: fixed(ds.brewTargetDuration), unit: 's' },
          dec: ds.lowerTarget,
          inc: ds.raiseTarget,
          decLabel: t`Shorten the shot`,
          incLabel: t`Lengthen the shot`,
        },
  ];
  const openAdjust = () => st.openAdjust(byWeight ? 'yield' : fields.at(-1).id);
  const field = fields.find(f => f.id === st.adjustField) ?? fields[0];

  // ── The current screen ───────────────────────────────────────────────────────────────────
  const progress = view === 'brewing' || view === 'done' ? shotProgress(ds) : 0;
  const zone =
    view === 'brewing' || view === 'done'
      ? shotZone(Math.floor((p?.e ?? 0) / 1000), fixed(ds.brewTargetDuration))
      : null;
  let words = null;
  let disc = null;
  let discPair = null; // Done (round 11): two discs side by side, { left, right }
  let sides = null;
  let sidesOpacity;
  let handle = false;
  let onHandle = st.openMenu;
  let bloom = { state: 'off' };
  let holes = [heroRef];

  const boilerBloom = () =>
    boiler === 'warming'
      ? { state: 'heat', p: heatOpenness(ds.currentTemperature, ds.targetTemperature) }
      : boiler === 'cooling'
        ? { state: 'cool' }
        : { state: 'rest' };
  const plusMinus = (dec, inc, decLabel, incLabel, disabled = false) => ({
    left: { glyph: 'minus', label: decLabel, onClick: dec, disabled },
    right: { glyph: 'plus', label: incLabel, onClick: inc, disabled },
  });

  switch (view) {
    case 'connecting':
      words = <ConnectingWords connected={connected} message={ds.systemMessage} />;
      break;
    case 'fault': {
      const temperatureFault = /temperature/i.test(ds.systemMessage || '');
      const tooHot = temperatureFault && Number(ds.currentTemperature) >= 125;
      words = (
        <FaultWords
          fault={tooHot ? 'hot' : temperatureFault ? 'sensor' : 'other'}
          temperature={ds.currentTemperature}
        />
      );
      break;
    }
    case 'standby':
      // The always-on clock: a dim clock on a darkened face, and a quiet glass power disc (round
      // 7: a power button, never the solid cream Start).
      words = <StandbyWords heroRef={heroRef} />;
      disc = <Disc kind='glass' glyph='power' label={t`Turn on`} onClick={powerOn} />;
      break;
    case 'menu':
      words = (
        <ModeMenu
          ds={ds}
          message={st.message}
          onHint={text => st.say(text, POWER_HINT_MS)}
          onChoose={id => {
            st.closeMenu();
            if (id !== ds.mode) ds.changeMode(id);
          }}
          onPowerOff={() => {
            st.closeMenu();
            ds.changeMode(0);
          }}
        />
      );
      holes = [];
      break;
    case 'flush':
      words = <FlushWords ds={ds} flushDuration={flushDuration} heroRef={heroRef} />;
      disc = (
        <Disc
          kind='stop'
          label={t`Stop`}
          onClick={() => {
            ds.stopFlush();
            ds.deactivate();
          }}
        />
      );
      bloom = { state: 'rest' };
      break;
    case 'brewing':
      words = (
        <BrewingWords
          ds={ds}
          zone={zone}
          chart={st.chart}
          live={live}
          onToggleChart={st.toggleChart}
          pairRef={pairRef}
          wordRef={wordRef}
        />
      );
      disc = <Disc kind='stop' label={t`Stop`} onClick={ds.deactivate} />;
      bloom = { state: 'shot', p: progress };
      holes = [pairRef, wordRef];
      break;
    case 'done':
      words = (
        <DoneWords
          ds={ds}
          zone={zone}
          boiler={boiler}
          message={st.message}
          chart={st.chart}
          live={live}
          onToggleChart={st.toggleChart}
          onFinish={ds.clear}
          pairRef={pairRef}
          wordRef={wordRef}
        />
      );
      // Round 11: Again on the left (solid ▶ when the boiler is back, else the dimmed glass one
      // that only says "Ready at 93°"), Steam on the right (the menu's Steam circle, as a glass
      // disc). The handle finishes the shot and opens the menu; the mode stays Brew.
      if (!st.doneQuiet)
        discPair = {
          left: ready ? (
            <Disc
              glyph='play'
              label={t({ message: 'Start', context: 'process action' })}
              onClick={ds.activate}
            />
          ) : (
            heating
          ),
          right: (
            <Disc
              kind='glass'
              glyph='jug'
              label={modeLabel(2)}
              onClick={() => {
                ds.clear();
                ds.changeMode(2);
              }}
            />
          ),
        };
      handle = true;
      onHandle = () => {
        ds.clear();
        st.openMenu();
      };
      bloom = { state: 'done', p: progress };
      holes = [pairRef, wordRef];
      break;
    case 'adjust':
      words = (
        <AdjustWords
          fields={fields}
          field={field.id}
          onField={st.openAdjust}
          value={field.value}
          heroRef={heroRef}
        />
      );
      sides = plusMinus(field.dec, field.inc, field.decLabel, field.incLabel, field.disabled);
      disc = (
        <Disc
          glyph='check'
          label={t`Done`}
          onClick={() => {
            st.closeAdjust();
            st.saved(t`Saved`);
          }}
        />
      );
      handle = true;
      bloom = { state: 'rest' };
      break;
    case 'steam':
      words = (
        <BoilerWords
          word={modeLabel(2)}
          ds={ds}
          boiler={boiler}
          message={st.message}
          warning={warning}
          warnings={warnings}
          heroRef={heroRef}
        />
      );
      sides = plusMinus(
        ds.lowerTemp,
        ds.raiseTemp,
        t`Lower the temperature`,
        t`Raise the temperature`,
      );
      sidesOpacity = 0.8;
      // Round 11: no disc at all, heating or ready. Steam has nothing to start: the knob on the
      // machine does the work, and the hero, "↑ 135°" and the left arc already say where it is.
      handle = true;
      bloom = boilerBloom();
      break;
    case 'water':
      if (ds.isActive || ds.isFinished) {
        words = <PouringWords word={modeLabel(3)} ds={ds} heroRef={heroRef} />;
        disc = ds.isActive ? (
          <Disc kind='stop' label={t`Stop`} onClick={ds.deactivate} />
        ) : (
          <Disc
            glyph='check'
            label={t({ message: 'Finish', context: 'process action' })}
            onClick={ds.clear}
          />
        );
        bloom = { state: 'rest' };
      } else {
        words = (
          <BoilerWords
            word={modeLabel(3)}
            ds={ds}
            boiler={boiler}
            message={st.message}
            warning={warning}
            warnings={warnings}
            heroRef={heroRef}
          />
        );
        sides = plusMinus(
          ds.lowerTemp,
          ds.raiseTemp,
          t`Lower the temperature`,
          t`Raise the temperature`,
        );
        sidesOpacity = 0.8;
        // Hot water pours once the boiler is at least at the water temperature.
        disc =
          boiler === 'warming' ? (
            heating
          ) : (
            <Disc glyph='play' label={t`Pour`} onClick={ds.activate} />
          );
        handle = true;
        bloom = boilerBloom();
      }
      break;
    case 'grind': {
      words = <GrindWords ds={ds} word={modeLabel(4)} heroRef={heroRef} />;
      if (ds.isActive) disc = <Disc kind='stop' label={t`Stop`} onClick={ds.deactivate} />;
      else if (ds.isFinished)
        disc = (
          <Disc
            glyph='check'
            label={t({ message: 'Finish', context: 'process action' })}
            onClick={ds.clear}
          />
        );
      else {
        disc = <Disc glyph='play' label={t`Start grinding`} onClick={ds.activate} />;
        sides = plusMinus(
          ds.lowerTarget,
          ds.raiseTarget,
          t`Lower the grind target`,
          t`Raise the grind target`,
        );
        handle = true;
      }
      bloom = { state: 'rest' };
      break;
    }
    default: {
      // brew
      words = (
        <BrewWords
          ds={ds}
          boiler={boiler}
          message={st.message}
          warning={warning}
          warnings={warnings}
          heroRef={heroRef}
          slide={favourites.slide}
          onAdjust={openAdjust}
          onTare={() => apiService?.send({ tp: 'req:scale:tare' })}
          canTare={scaleSource === 'hardware'}
        />
      );
      if (ready) {
        disc = (
          <Disc
            glyph='play'
            label={t({ message: 'Start', context: 'process action' })}
            onClick={ds.activate}
          />
        );
        if (favourites.can) {
          sides = {
            left: {
              glyph: 'chevL',
              label: t`Previous favourite`,
              onClick: () => favourites.step(-1),
            },
            right: { glyph: 'chevR', label: t`Next favourite`, onClick: () => favourites.step(1) },
          };
          sidesOpacity = 0.35;
        }
      } else if (boiler === 'cooling') {
        // Too hot for coffee: a flush cools the group fastest.
        disc = (
          <Disc kind='glass' glyph='flush' label={t`Flush to cool down`} onClick={ds.startFlush} />
        );
      } else {
        disc = heating;
      }
      handle = true;
      bloom = boilerBloom();
    }
  }

  // ── Arcs: the boiler left, the cup weight right during a shot ──────────────────────────────
  // Left (round 7): on every screen of a machine that is on, a tick at the mode's target on a
  // scale fixed per mode, the fill up to the reading; honey while it travels (to the tick, or
  // back down past it), cream at the target. A shot keeps it cream: the dip while brewing is not
  // a journey.
  const sensorFault =
    view === 'fault' &&
    /temperature/i.test(ds.systemMessage || '') &&
    Number(ds.currentTemperature) < 125;
  const hotFault = view === 'fault' && Number(ds.currentTemperature) >= 125;
  const boilerLeft = () => {
    const arc = boilerArc({
      mode: ds.mode,
      current: ds.currentTemperature,
      target: ds.targetTemperature,
    });
    return { ...arc, moving: arc.moving && view !== 'brewing' };
  };
  // Right (round 9): during a shot and on Done, the weight in the cup on 0 to 1.25 x the target
  // yield, with a tick at the target; honey below it, cream from it, dashed when estimated (no
  // scale). Pressure is not on the rim any more: the live chart keeps it.
  const cupRight = () => {
    if (view !== 'brewing' && view !== 'done') return undefined;
    const arc = weightArc({
      target: ds.targetWeight,
      scale: !!ds.volumetricAvailable,
      weight: Number(ds.currentWeight),
      volume: Number(ds.currentCoffeeVolume),
    });
    if (!arc) return undefined;
    const grams = arc.value === null ? null : Math.round(arc.value * 10) / 10;
    const yieldG = Math.round(arc.setpoint * 10) / 10;
    const label =
      grams === null
        ? t`Cup weight, target ${yieldG} g`
        : arc.dashed
          ? t`Cup about ${grams} g, target ${yieldG} g`
          : t`Cup ${grams} g, target ${yieldG} g`;
    return { ...arc, label };
  };
  const arcs = sensorFault
    ? { left: { state: 'error' } }
    : hotFault
      ? { left: { ...ARC_SCALE.steam, value: ds.currentTemperature, moving: true } }
      : WITHOUT_ARCS.has(view)
        ? null
        : {
            left: boilerLeft(),
            right: cupRight(),
          };

  const progressbar =
    view === 'brewing'
      ? {
          role: 'progressbar',
          'aria-label': t`Shot`,
          'aria-valuemin': 0,
          'aria-valuemax': 100,
          'aria-valuenow': Math.round(progress * 100),
        }
      : { role: 'region', 'aria-label': t`Machine` };

  return (
    <Stage
      className={`hm-stage ${view === 'standby' ? 'hm-stage--aod' : ''}`}
      arcs={arcs}
      bloom={
        <Bloom
          state={st.chart ? 'off' : bloom.state}
          p={bloom.p}
          swellKey={st.readyAt}
          holes={holes}
          clearText
        />
      }
      {...progressbar}
    >
      <StageSwap swapKey={view}>{words}</StageSwap>
      {sides && <StageSides left={sides.left} right={sides.right} opacity={sidesOpacity} />}
      {discPair ? (
        <>
          <StageDisc x={186}>{discPair.left}</StageDisc>
          <StageDisc x={294}>{discPair.right}</StageDisc>
        </>
      ) : (
        <StageDisc>{disc}</StageDisc>
      )}
      {handle && <Handle onClick={onHandle} />}
    </Stage>
  );
}
