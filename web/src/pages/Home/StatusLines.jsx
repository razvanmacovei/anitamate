import { useContext } from 'preact/hooks';
import { useLingui } from '@lingui/react/macro';
import { ApiServiceContext } from '../../services/ApiService.js';
import { activeWarnings, WARNING_LEVEL } from '../../utils/warnings.js';
import { Glyph, InlineNotice, Numeral, TextLink } from '../../ui/index.js';
import { boilerSentence } from './format.js';

/**
 * The sentences under the instrument (spec 5.3 phone state line), news only: how the boiler is
 * doing, the steam boiler on dual boilers, active warnings, water levels, the hardware scale with
 * "Tare", and the way to standby.
 */
export function StatusLines({
  ds,
  connected,
  adjusting,
  steadySince,
  activeScaleSource,
  className = '',
}) {
  const { t } = useLingui();
  const apiService = useContext(ApiServiceContext);
  if (!connected) return null;

  const now = Date.now();
  const mode = ds.mode;
  const idle = !ds.isActive && !ds.isFinished;
  const lines = [];
  const warnings = mode !== 0 ? activeWarnings(ds.warnings) : [];
  const unstable = warnings.some(w => w.key === 'temperature');

  // Boiler state for the idle modes; the instrument tells the story while a process runs.
  if (ds.systemReady && mode !== 0) {
    let sentence = '';
    if (mode === 2) {
      const near = Math.abs(ds.targetTemperature - ds.currentTemperature) < 5;
      sentence = near
        ? t`Ready to steam, open wand`
        : boilerSentence(ds.currentTemperature, ds.targetTemperature, null, now, unstable);
    } else if (mode === 3 && ds.isActive) {
      sentence = t`Pouring`;
    } else if ((mode === 1 || mode === 3) && idle && !ds.isFlushing) {
      sentence = boilerSentence(
        ds.currentTemperature,
        ds.targetTemperature,
        steadySince,
        now,
        unstable,
      );
    }
    if (sentence)
      lines.push(
        <p key='state' className='text-label text-roast' aria-live='polite'>
          {sentence}
        </p>,
      );
  }

  // Dual boilers keep steam on its own heater; it can be switched from here (was the metric cell).
  if (ds.dualBoiler) {
    const cst = Number.isFinite(ds.currentSteamTemperature)
      ? ds.currentSteamTemperature.toFixed(0)
      : '-';
    const tst = Number.isFinite(ds.targetSteamTemperature)
      ? ds.targetSteamTemperature.toFixed(0)
      : '-';
    const canToggle = mode !== 0 && ds.systemReady && ds.steamControlsAvailable;
    lines.push(
      <p key='steam' className='text-label text-roast flex flex-wrap justify-center gap-x-4'>
        <span>
          {mode === 0
            ? t`Steam boiler off in standby`
            : ds.steamActive
              ? t`Steam boiler on, ${cst} of ${tst} °C`
              : t`Steam boiler off`}
        </span>
        {canToggle && (
          <TextLink onClick={ds.toggleSteam}>
            {ds.steamActive ? t`Turn steam off` : t`Turn steam on`}
          </TextLink>
        )}
      </p>,
    );
  }

  for (const w of warnings) {
    lines.push(
      <InlineNotice key={w.key} tone={w.level === WARNING_LEVEL.ERROR ? 'error' : 'warning'}>
        {w.label}
      </InlineNotice>,
    );
  }
  if (ds.hasSteamLevel && ds.steamBoilerLow === true) {
    lines.push(
      <InlineNotice key='steam-low' tone='warning'>
        {t`The steam boiler is low on water`}
      </InlineNotice>,
    );
  }
  if (ds.albaWaterLevelAvailable && ds.waterLevelPercent == null) {
    lines.push(
      <p key='alba' className='text-caption text-roast font-medium'>
        {t`Set the tank distances in Settings to see the water level.`}{' '}
        <TextLink href='/settings/machine'>{t`Open Settings`}</TextLink>
      </p>,
    );
  }

  // The hardware scale is the one the web can tare (req:scale:tare).
  if (activeScaleSource === 'hardware' && (mode === 1 || mode === 4)) {
    lines.push(
      <p key='scale' className='text-label text-roast flex items-center justify-center gap-3'>
        <Glyph name='scale' size={20} />
        <Numeral
          value={ds.currentWeight ?? 0}
          decimals={1}
          unit='g'
          className='text-figure-sm text-ink'
        />
        <TextLink onClick={() => apiService?.send({ tp: 'req:scale:tare' })}>{t`Tare`}</TextLink>
      </p>,
    );
  }

  if (ds.systemReady && mode !== 0 && !ds.isActive && !adjusting) {
    lines.push(
      <TextLink key='standby' onClick={() => ds.changeMode(0)} className='mt-1'>
        {t`Go to standby`}
      </TextLink>,
    );
  }

  if (!lines.length) return null;
  return <div className={`flex flex-col items-center gap-3 text-center ${className}`}>{lines}</div>;
}
