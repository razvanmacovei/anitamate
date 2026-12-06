import { useCallback, useContext, useEffect, useState } from 'preact/hooks';
import { Trans, useLingui } from '@lingui/react/macro';
import { msg } from '@lingui/core/macro';
import { ApiServiceContext, machine } from '../../services/ApiService.js';
import { Field, Toggle } from '../../ui/Field.jsx';
import { Capsule, TextLink } from '../../ui/Controls.jsx';
import { Instrument } from '../../ui/Instrument.jsx';
import { Numeral } from '../../ui/Numeral.jsx';
import { Ruler } from '../../ui/Ruler.jsx';
import { Caption, Links, Note, Section } from '../../ui/settings/parts.jsx';
import { InfoNote } from './InfoNote.jsx';

const REASONS = {
  sensor: msg`The temperature sensor returned an invalid reading. Check the thermocouple and its wiring.`,
  alreadyHot: msg`The boiler is already hot, so the heater works.`,
  noRise: msg`The temperature did not rise. Check the heater wiring, the SSR and the thermal fuses.`,
  noPressure: msg`No pressure was measured. Check that the water tank is full, prime the pump and check the pressure sensor wiring.`,
  lowPressure: msg`Pressure stayed below 10 bar. Prime the pump and check for leaks and the OPV setting.`,
  noRelease: msg`Pressure did not drop after opening the 3-way valve. Check the valve and its wiring.`,
  highPressure: msg`Pressure peaked above 12.5 bar. That works, but you may want to adjust the OPV to around 10 to 11 bar.`,
};

const REQUEST_ERRORS = {
  busy: msg`The machine is busy. Stop the running process and try again.`,
  notReady: msg`The controller is not connected yet.`,
  noPressureSensor: msg`No pressure sensor was detected.`,
  ackRequired: msg`Please confirm the safety notice first.`,
};

function useSetupTest(name) {
  const apiService = useContext(ApiServiceContext);
  const [status, setStatus] = useState(null);
  const [error, setError] = useState(null);

  useEffect(() => {
    const id = apiService.on('evt:setup:test', event => {
      if (event.test === name) setStatus(event);
    });
    return () => apiService.off('evt:setup:test', id);
  }, [apiService, name]);

  const start = useCallback(
    async (extra = {}) => {
      setError(null);
      setStatus({ state: 'running', phase: 'starting' });
      try {
        const res = await apiService.request({ tp: 'req:setup:test:start', test: name, ...extra });
        if (!res.success) {
          setStatus(null);
          setError(res.error || 'unknown');
        }
      } catch {
        setStatus(null);
        setError('notReady');
      }
    },
    [apiService, name],
  );

  const abort = useCallback(() => {
    apiService.request({ tp: 'req:setup:test:abort' }).catch(() => {});
  }, [apiService]);

  return { status, error, start, abort };
}

function ResultAlert({ status, error }) {
  const { t, i18n } = useLingui();
  if (error) {
    const text = REQUEST_ERRORS[error];
    return (
      <InfoNote tone='error' title={t`The test did not start`}>
        {text ? i18n._(text) : error}
      </InfoNote>
    );
  }
  if (!status || status.state === 'running') return null;
  const reason = status.reason && REASONS[status.reason] ? i18n._(REASONS[status.reason]) : null;
  if (status.state === 'aborted') {
    return (
      <InfoNote tone='warning' title={t`The test was stopped`}>
        <Trans>It stopped before it finished.</Trans>
      </InfoNote>
    );
  }
  const passed = status.state === 'passed';
  return (
    <InfoNote
      tone={passed ? 'success' : 'error'}
      title={passed ? t`The test passed` : t`The test failed`}
    >
      {reason}
    </InfoNote>
  );
}

function HeaterTest({ test }) {
  const { t } = useLingui();
  const { status, error, start, abort } = test;
  const running = status?.state === 'running';
  const rise = Math.max(0, Number(status?.rise) || 0);
  const targetRise = Number(status?.targetRise) || 2.5;
  const riseText = rise.toFixed(1);
  const targetText = targetRise.toFixed(1);

  return (
    <Section
      title={t`Heating test`}
      help={t`The heater runs at full power for up to 10 seconds. The test passes once the boiler has warmed by a few degrees, which can take up to 30 more seconds on a larger boiler.`}
    >
      {running && (
        <div className='py-3' role='status'>
          <Ruler
            value={Math.min(rise, targetRise) / targetRise}
            width={240}
            label={
              <Numeral value={rise} decimals={1} unit='°C' className='text-figure-sm text-cream' />
            }
            ariaLabel={t`Temperature rise: ${riseText} of ${targetText} °C`}
          />
          {status.phase === 'settling' && (
            <Caption className='mt-2'>{t`Heater off, waiting for the temperature to rise`}</Caption>
          )}
        </div>
      )}
      <ResultAlert status={status} error={error} />
      <Links className='pt-2'>
        {running ? (
          <TextLink onClick={abort}>{t`Stop`}</TextLink>
        ) : (
          <Capsule kind='glass' onClick={() => start()}>
            {status ? t`Run it again` : t`Start the heating test`}
          </Capsule>
        )}
      </Links>
    </Section>
  );
}

function PressureTest({ test }) {
  const { t } = useLingui();
  const { status, error, start, abort } = test;
  const [acknowledged, setAcknowledged] = useState(false);
  const running = status?.state === 'running';
  const peak = Number(status?.maxPressure).toFixed(1);
  const residual = Number(status?.residualPressure).toFixed(1);

  return (
    <Section
      title={t`Pressure test`}
      help={t`The pump runs with the 3-way valve closed until the pressure stops rising. Then the pump stops and the valve opens, which should bring the pressure back to about 0 bar.`}
    >
      <InfoNote tone='warning' title={t`Hot water under pressure`}>
        <ul className='m-0 list-disc pl-5'>
          <li>
            <Trans>Fill the water tank and close the steam knob.</Trans>
          </li>
          <li>
            <Trans>
              Remove the portafilter and put a cup under the group head: hot water comes out when
              the valve opens. Keep your hands clear.
            </Trans>
          </li>
          <li>
            <Trans>Make sure the drip tray is in place.</Trans>
          </li>
        </ul>
      </InfoNote>
      <Field label={t`I have read this and the machine is ready`}>
        {id => (
          <Toggle id={id} checked={acknowledged} disabled={running} onChange={setAcknowledged} />
        )}
      </Field>
      {running && (
        <div
          className='flex flex-wrap items-baseline justify-center gap-x-6 gap-y-2 py-2'
          role='status'
        >
          <Caption>
            {status.phase === 'releasing'
              ? t`Valve open, releasing the pressure`
              : t`Building pressure`}
          </Caption>
          {status.maxPressure > 0 && (
            <span className='inline-flex items-baseline gap-2'>
              <Caption>{t`peak`}</Caption>
              <Numeral
                value={Number(status.maxPressure)}
                decimals={1}
                unit='bar'
                className='text-figure-sm text-cream'
              />
            </span>
          )}
        </div>
      )}
      {status && !running && status.maxPressure !== undefined && status.state !== 'aborted' && (
        <Note className='mx-auto py-2 text-center'>
          {t`The pressure peaked at ${peak} bar and dropped to ${residual} bar after the release.`}
        </Note>
      )}
      <ResultAlert status={status} error={error} />
      <Links className='pt-2'>
        {running ? (
          <TextLink onClick={abort}>{t`Stop`}</TextLink>
        ) : (
          <Capsule kind='glass' disabled={!acknowledged} onClick={() => start({ ack: true })}>
            {status ? t`Run it again` : t`Start the pressure test`}
          </Capsule>
        )}
      </Links>
    </Section>
  );
}

export function TestStep() {
  const { t } = useLingui();
  const hasPressure = machine.value.capabilities.pressure;
  const heater = useSetupTest('heater');
  const pressure = useSetupTest('pressure');
  const temp = heater.status?.temp ?? machine.value.status.currentTemperature;
  const bar = pressure.status?.pressure ?? machine.value.status.currentPressure;
  const tempValue = Number.isFinite(Number(temp)) ? Number(temp) : 0;
  const barValue = Number.isFinite(Number(bar)) ? Number(bar) : 0;
  const running =
    heater.status?.state === 'running'
      ? t`Heating test running`
      : pressure.status?.state === 'running'
        ? t`Pressure test running`
        : t`Live readings`;

  return (
    <div>
      <Note className='mx-auto text-center text-balance'>
        <Trans>
          Let's make sure everything is wired up correctly. Fill the water tank before you start.
        </Trans>
      </Note>
      <div className='my-8 flex justify-center'>
        <Instrument
          radius={140}
          left={{ value: tempValue, state: 'ok' }}
          right={{ value: barValue, state: hasPressure ? 'ok' : 'idle' }}
          contentClassName='justify-center'
        >
          <Numeral
            value={tempValue}
            decimals={1}
            deg
            size={60}
            className='text-cream'
            label={t`Boiler temperature`}
          />
          {hasPressure && (
            <Numeral
              value={barValue}
              decimals={1}
              unit='bar'
              className='text-figure-sm text-latte mt-4'
              label={t`Pressure`}
            />
          )}
          <Caption className='mt-4 text-center'>{running}</Caption>
        </Instrument>
      </div>
      <div className='desk:gap-12 flex flex-col gap-10'>
        {hasPressure && <PressureTest test={pressure} />}
        <HeaterTest test={heater} />
      </div>
    </div>
  );
}
