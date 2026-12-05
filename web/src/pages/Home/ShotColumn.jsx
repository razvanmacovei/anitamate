import { useState } from 'preact/hooks';
import { useLingui } from '@lingui/react/macro';
import { cleanName } from '../ShotAnalyzer/utils/formatting.js';
import { clock24hSignal } from '../../utils/dashboardManager.js';
import { EmptyState, ErrorState, ListRow, Loading, Pair, TextLink } from '../../ui/index.js';
// Chart.js lives in this lazy page chunk only (ui/README rule 10).
import { RecorderChart, RecorderLegend } from '../../ui/RecorderChart.jsx';
import { shotWhen, temperatureRange } from './format.js';
import { useShotSamples } from './useShotData.js';

const fixed1 = v => (Number.isFinite(v) && v > 0 ? v : null);

function Heading({ desk, title, aside }) {
  return (
    <div className='flex items-baseline justify-between gap-4'>
      <h2 className={desk ? 'text-h2' : 'text-h2-sm'}>{title}</h2>
      {aside && <span className='text-caption text-roast truncate text-right'>{aside}</span>}
    </div>
  );
}

function EarlierRow({ shot, desk }) {
  const { t } = useLingui();
  const when = shotWhen(shot.timestamp, !clock24hSignal.value);
  const name = cleanName(shot.profile) || t({ message: 'Unknown', context: 'profile' });
  const figures = (
    <Pair
      separator={false}
      className={`${desk ? 'text-figure' : 'text-figure-sm'} text-ink`}
      items={[
        { value: shot.duration > 0 ? Math.round(shot.duration / 1000) : null, unit: 's' },
        ...(fixed1(shot.volume) ? [{ value: shot.volume, decimals: 1, unit: 'g' }] : []),
      ]}
    />
  );
  return (
    <ListRow href={`/history?shot=${shot.id}`} aria-label={t`Shot from ${when}, ${name}`}>
      {desk ? (
        <span className='grid grid-cols-[160px_150px_minmax(0,1fr)] items-baseline gap-4'>
          <span className='text-caption text-roast'>{when}</span>
          {figures}
          <span className='text-label text-roast truncate'>{name}</span>
        </span>
      ) : (
        <span className='flex items-baseline justify-between gap-4'>
          <span className='min-w-0'>
            <span className='text-label text-ink block truncate'>{name}</span>
            <span className='text-caption text-roast block'>{when}</span>
          </span>
          {figures}
        </span>
      )}
    </ListRow>
  );
}

/**
 * The right column (desktop) or the part under the instrument (phone), spec 5.3: "This shot" with
 * the live recorder chart while brewing, else "Last shot" with its figures and chart; the legend
 * sentence; "Earlier" with the shots before it. Both link to the shot in History.
 */
export function ShotColumn({ ds, desk, live, recent, profileName, dose }) {
  const { t } = useLingui();
  const [show, setShow] = useState({
    pressure: true,
    weight: true,
    temperature: true,
    flow: false,
  });
  const toggle = key => setShow(s => ({ ...s, [key]: !s[key] }));

  const shots = recent.shots;
  const last = live ? null : shots[0];
  const stored = useShotSamples(last?.id ?? null);
  const earlier = (
    live ? shots.filter(s => s.timestamp * 1000 < live.start - 5000) : shots.slice(1)
  ).slice(0, 3);
  const range = temperatureRange(ds.targetTemperature);
  const chartProps = {
    show,
    temperatureRange: range,
    size: desk ? 'full' : 'compact',
    className: desk ? 'mt-6' : 'mt-4 -mx-1',
  };

  let top;
  if (live?.active) {
    const doseText = dose > 0 ? dose.toFixed(1) : null;
    const name = profileName || t({ message: 'Default', context: 'profile' });
    top = (
      <>
        <Heading
          desk={desk}
          title={t`This shot`}
          aside={doseText ? t`${name}, from ${doseText} g` : name}
        />
        <RecorderChart
          {...chartProps}
          samples={live.samples}
          phases={live.phases}
          duration={Math.max(30, Math.ceil((live.elapsed / 1000 + 4) / 10) * 10)}
          live
          ariaLabel={t`Live chart of this shot`}
        />
      </>
    );
  } else if (live) {
    const weight = live.samples.at(-1)?.weight;
    top = (
      <>
        <Heading desk={desk} title={t`Last shot`} aside={t`Just now`} />
        <Pair
          separator={false}
          as='div'
          className='text-ink mt-4 text-[36px]'
          items={[
            { value: Math.floor(live.elapsed / 1000), unit: 's' },
            ...(weight > 0 ? [{ value: weight, decimals: 1, unit: 'g' }] : []),
          ]}
        />
        <RecorderChart
          {...chartProps}
          samples={live.samples}
          phases={live.phases}
          ariaLabel={t`Chart of the last shot`}
        />
      </>
    );
  } else if (last) {
    top = (
      <>
        <Heading
          desk={desk}
          title={t`Last shot`}
          aside={
            <TextLink
              href={`/history?shot=${last.id}`}
              aria-label={t`Open the last shot in History`}
              className='text-caption'
            >
              {shotWhen(last.timestamp, !clock24hSignal.value) || t`Open in History`}
            </TextLink>
          }
        />
        <Pair
          separator={false}
          as='div'
          className='text-ink mt-4 text-[36px]'
          items={[
            { value: last.duration > 0 ? Math.round(last.duration / 1000) : null, unit: 's' },
            ...(fixed1(last.volume) ? [{ value: last.volume, decimals: 1, unit: 'g' }] : []),
          ]}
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
    top = <Loading />;
  } else if (recent.error) {
    top = (
      <ErrorState
        title={t`The recent shots could not be loaded`}
        action={<TextLink onClick={recent.reload}>{t`Try again`}</TextLink>}
      >
        {t`The machine did not answer. Check that it is on and on the same network.`}
      </ErrorState>
    );
  } else {
    top = (
      <EmptyState title={t`No shots yet`}>
        {t`Shots appear here as soon as one finishes.`}
      </EmptyState>
    );
  }

  const charted = !!(live || (last && stored?.samples.length));

  return (
    <section aria-label={t`Shots`}>
      {top}
      {charted && (
        <RecorderLegend
          className='mt-1'
          show={show}
          flow
          temperatureRange={range}
          onToggle={toggle}
        />
      )}
      {earlier.length > 0 && (
        <div className={desk ? 'mt-14' : 'mt-12'}>
          <h3 className='text-h3 mb-3'>{t`Earlier`}</h3>
          {earlier.map(shot => (
            <EarlierRow key={shot.id} shot={shot} desk={desk} />
          ))}
        </div>
      )}
    </section>
  );
}
