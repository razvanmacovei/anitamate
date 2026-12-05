import { useState } from 'preact/hooks';
import { useLingui } from '@lingui/react/macro';
import { clock24hSignal } from '../../utils/dashboardManager.js';
import { ErrorState, Loading, Pair, TextLink } from '../../ui/index.js';
// Chart.js lives in this lazy page chunk only (ui/README rule 10).
import { RecorderChart, RecorderLegend } from '../../ui/RecorderChart.jsx';
import { shotWhen, temperatureRange } from './format.js';
import { useShotSamples } from './useShotData.js';

const fixed = v => (Number.isFinite(v) && v > 0 ? v : null);
const MIN_LIVE_SAMPLES = 8;

/** The section title, centred, with a quiet latte line under it (the date, or "Just now"). */
function Heading({ title, aside }) {
  return (
    <div className='flex flex-col items-center gap-1 text-center'>
      <h2 className='text-section font-display text-cream'>{title}</h2>
      {aside && <div className='text-small text-latte'>{aside}</div>}
    </div>
  );
}

/** "28 s  36.4 g  9.1 bar  2.1 ml/s": the shot in figures, small, centred. */
function Figures({ seconds, grams, pressure, flow }) {
  const items = [{ value: seconds, unit: 's' }];
  if (fixed(grams)) items.push({ value: grams, decimals: 1, unit: 'g' });
  if (fixed(pressure)) items.push({ value: pressure, decimals: 1, unit: 'bar' });
  if (fixed(flow)) items.push({ value: flow, decimals: 1, unit: 'ml/s' });
  return (
    <Pair
      separator={false}
      as='div'
      className='text-figure text-cream mt-4 text-center'
      unitScale={0.42}
      items={items}
    />
  );
}

/**
 * Under the Stage (plan 7.1): "Last shot" with its figures, the recorder chart and its legend,
 * then one link to History. During a shot it is the live chart ("This shot"); the shots before
 * it live in History.
 */
export function ShotColumn({ ds, desk, live: liveShot, recent, stats }) {
  const { t } = useLingui();
  const [show, setShow] = useState({
    pressure: true,
    weight: true,
    temperature: true,
    flow: false,
  });
  const toggle = key => setShow(s => ({ ...s, [key]: !s[key] }));

  // A finished shot the page only saw the end of (opened late, or reloaded) has one or two live
  // points: show the stored record instead, which History saves once the scale has settled.
  const live =
    liveShot && (liveShot.active || liveShot.samples.length >= MIN_LIVE_SAMPLES) ? liveShot : null;

  const last = live ? null : recent.shots[0];
  const stored = useShotSamples(last?.id ?? null);
  const range = temperatureRange(ds.targetTemperature);
  const chartProps = {
    show,
    temperatureRange: range,
    size: desk ? 'full' : 'compact',
    className: desk ? 'mt-8' : 'mt-6',
  };

  let body;
  if (live) {
    const weight = live.samples.at(-1)?.weight;
    body = (
      <>
        <Heading
          title={live.active ? t`This shot` : t`Last shot`}
          aside={live.active ? ds.selectedProfile : t`Just now`}
        />
        {!live.active && (
          <Figures
            seconds={Math.floor(live.elapsed / 1000)}
            grams={weight}
            pressure={stats?.maxPressure}
            flow={stats?.avgFlow}
          />
        )}
        <RecorderChart
          {...chartProps}
          samples={live.samples}
          phases={live.phases}
          duration={
            live.active ? Math.max(30, Math.ceil((live.elapsed / 1000 + 4) / 10) * 10) : undefined
          }
          live={live.active}
          ariaLabel={live.active ? t`Live chart of this shot` : t`Chart of the last shot`}
        />
      </>
    );
  } else if (last) {
    body = (
      <>
        <Heading
          title={t`Last shot`}
          aside={
            <TextLink
              href={`/history?shot=${last.id}`}
              aria-label={t`Open the last shot in History`}
            >
              {shotWhen(last.timestamp, !clock24hSignal.value) || t`Open in History`}
            </TextLink>
          }
        />
        <Figures
          seconds={last.duration > 0 ? Math.round(last.duration / 1000) : null}
          grams={last.volume}
          pressure={last.maxPressure}
          flow={last.avgFlow}
        />
        {stored?.samples.length ? (
          <RecorderChart
            {...chartProps}
            samples={stored.samples}
            phases={stored.phases}
            ariaLabel={t`Chart of the last shot`}
          />
        ) : (
          <div style={{ height: desk ? '294px' : '146px' }} aria-hidden='true' />
        )}
      </>
    );
  } else if (recent.loading) {
    body = <Loading />;
  } else if (recent.error) {
    body = (
      <ErrorState
        title={t`The recent shots could not be loaded`}
        action={<TextLink onClick={recent.reload}>{t`Try again`}</TextLink>}
      >
        {t`The machine did not answer. Check that it is on and on the same network.`}
      </ErrorState>
    );
  } else {
    // No shots yet: the Stage says enough, nothing to show here.
    return null;
  }

  const charted = !!(live || (last && stored?.samples.length));

  return (
    <section aria-label={t`Shots`} className='flex flex-col items-stretch'>
      {body}
      {charted && (
        <RecorderLegend
          className='mt-2 text-center'
          show={show}
          flow
          temperatureRange={range}
          onToggle={toggle}
        />
      )}
      {(live || last) && (
        <TextLink href='/history' className='mt-6 self-center'>
          {t`All shots`}
        </TextLink>
      )}
    </section>
  );
}
