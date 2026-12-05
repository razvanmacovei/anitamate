import { computed } from '@preact/signals';
import { Trans, useLingui } from '@lingui/react/macro';
import { machine } from '../../services/ApiService.js';
import { PHASE } from '../../components/PumpFlowCalibration/constants.js';
import { usePumpFlowCalibration } from '../../components/PumpFlowCalibration/usePumpFlowCalibration.js';
import { Field } from '../Field.jsx';
import { Capsule, TextLink } from '../Controls.jsx';
import { Glyph } from '../Glyph.jsx';
import { Numeral } from '../Numeral.jsx';
import { Caption, Links, Note } from './parts.jsx';

const connected = computed(() => machine.value.connected);

const TONE = {
  err: 'text-honey',
  ok: 'text-cream',
  warn: 'text-latte',
};

/** The progress log as plain lines; failures carry the honey alert (no terminal panel, no box). */
function Log({ logs }) {
  return (
    <ol
      className='m-0 mx-auto mt-4 flex max-h-56 w-fit max-w-full list-none flex-col gap-1 overflow-auto p-0'
      aria-live='polite'
    >
      {logs.map(l => (
        <li
          key={l.key}
          className={`text-small flex items-start gap-2 ${TONE[l.tone] || 'text-latte'}`}
        >
          {l.tone === 'err' ? (
            <Glyph name='alert' size={16} className='mt-[1px] flex-none' />
          ) : l.tone === 'ok' ? (
            <Glyph name='check' size={16} className='mt-[1px] flex-none' />
          ) : (
            <span aria-hidden='true' className='inline-block w-4 flex-none' />
          )}
          <span>{l.msg}</span>
        </li>
      ))}
    </ol>
  );
}

/** "10.205,5.521" (flow at 1 bar, flow at 9 bar) as two numbers, or null when malformed. */
function parseCoeffs(value) {
  const parts = String(value ?? '')
    .split(',')
    .map(v => Number.parseFloat(v));
  return parts.length === 2 && parts.every(Number.isFinite) ? parts : null;
}

/** The pump coefficients as two figures with their pressure, never as one raw "X,Y" string. */
function Coefficients({ value }) {
  const coeffs = parseCoeffs(value);
  if (!coeffs) return <span className='text-body text-latte'>{value || '-'}</span>;
  const [low, high] = coeffs;
  const figure = v => (
    <Numeral value={v} decimals={2} unit='ml/s' className='text-figure-sm text-cream' />
  );
  return (
    <span className='text-body text-latte flex flex-col items-end gap-1 max-sm:items-center'>
      <span className='flex items-baseline gap-[0.35em]'>
        <Trans>{figure(low)} at 1 bar</Trans>
      </span>
      <span className='flex items-baseline gap-[0.35em]'>
        <Trans>{figure(high)} at 9 bar</Trans>
      </span>
    </span>
  );
}

function PressureResult({ title, a }) {
  const { t } = useLingui();
  const actual = a.actualFlow.toFixed(3);
  const estimated = a.estimatedFlow.toFixed(3);
  return (
    <Field label={title} help={t`Measured ${actual} ml/s, estimated ${estimated} ml/s`}>
      <span className='text-small text-latte'>{t`factor`}</span>
      <Numeral value={a.factor.toFixed(4)} className='text-figure-sm text-cream' />
    </Field>
  );
}

/**
 * Pump flow calibration (Settings > Calibration). The state machine, WebSocket traffic and the
 * save are unchanged in `components/PumpFlowCalibration/usePumpFlowCalibration.js`; this file only
 * renders it in the settings language.
 */
export function PumpFlowCalibration({ currentCoeffs, onApplied }) {
  const { t } = useLingui();
  const { phase, logs, results, saving, saved, start, apply, reset } = usePumpFlowCalibration({
    currentCoeffs,
    onApplied,
  });
  const busy = phase === PHASE.RUNNING || phase === PHASE.ANALYZING;

  return (
    <div>
      {phase === PHASE.IDLE && (
        <>
          <Note className='mx-auto mt-1 text-center text-balance'>
            <Trans>
              Put a cup on a scale under the steam wand. Close the steam valve just enough for the
              machine to reach the target pressure in each Build phase. During the shot, adjust the
              valve so the pressure reaches 1 bar, then 9 bar, and hold it steady in the Measure
              phases (10 s each).
            </Trans>
          </Note>
          <Field label={t`Current coefficients`} help={t`Pump flow at 1 bar and at 9 bar`}>
            <Coefficients value={currentCoeffs} />
          </Field>
        </>
      )}

      {busy && (
        <Note role='status' className='mx-auto mt-1 text-center'>
          {phase === PHASE.RUNNING ? t`Running the calibration shot` : t`Analysing the shot`}
        </Note>
      )}

      {logs.length > 0 && <Log logs={logs} />}

      {phase === PHASE.DONE && results && (
        <div className='mt-4'>
          <PressureResult title='1 bar' a={results.oneBar} />
          <PressureResult title='9 bar' a={results.nineBar} />
          <Field label={t`New coefficients`}>
            <Coefficients value={results.newCoeffs} />
          </Field>
          <Field label={t`Current coefficients`}>
            <Coefficients value={currentCoeffs} />
          </Field>
        </div>
      )}

      <Links className='mt-6'>
        {phase === PHASE.IDLE && (
          <Capsule kind='glass' disabled={!connected.value} onClick={start}>
            {t`Start calibration`}
          </Capsule>
        )}
        {phase === PHASE.IDLE && !connected.value && (
          <Caption>{t`Not connected to the machine`}</Caption>
        )}
        {phase === PHASE.DONE && !saved && (
          <>
            <Capsule disabled={saving} onClick={apply}>
              {saving ? t`Saving` : t`Save to the machine`}
            </Capsule>
            <TextLink disabled={saving} onClick={() => reset()}>
              {t`Discard`}
            </TextLink>
          </>
        )}
        {phase === PHASE.DONE && saved && (
          <>
            <Caption role='status'>{t`Saved`}</Caption>
            <TextLink onClick={() => reset()}>{t`Done`}</TextLink>
          </>
        )}
        {phase === PHASE.ERROR && (
          <>
            <Capsule kind='glass' onClick={start}>
              {t`Try again`}
            </Capsule>
            <TextLink onClick={() => reset()}>{t`Back`}</TextLink>
          </>
        )}
      </Links>
    </div>
  );
}
