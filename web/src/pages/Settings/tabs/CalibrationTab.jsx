import { useState, useEffect, useCallback, useContext } from 'preact/hooks';
import { computed } from '@preact/signals';
import { Trans, useLingui } from '@lingui/react/macro';
import { ApiServiceContext, machine } from '../../../services/ApiService.js';
import { Field, Input } from '../../../ui/Field.jsx';
import { Capsule, TextLink } from '../../../ui/Controls.jsx';
import { Numeral } from '../../../ui/Numeral.jsx';
import { Ruler } from '../../../ui/Ruler.jsx';
import { Sparkline } from '../../../ui/ListRow.jsx';
import { InlineNotice } from '../../../ui/States.jsx';
import { useIsDesktop } from '../../../ui/useMediaQuery.js';
import { Links, Note, Section } from '../../../ui/settings/parts.jsx';
import { PumpFlowCalibration } from '../../../ui/settings/PumpFlowCalibration.jsx';

const temperature = computed(() => machine.value.status.currentTemperature);

/** The boiler curve since autotune started, as a honey trace: watch it rise and bend. */
function TemperatureTrace({ since, width }) {
  const { t } = useLingui();
  const samples = machine.value.history.filter(
    h => h.timestamp?.getTime?.() >= since - 10000 && Number.isFinite(h.currentTemperature),
  );
  if (samples.length < 2) return null;
  const temps = samples.map(h => h.currentTemperature);
  const lo = Math.floor(Math.min(...temps)) - 2;
  const hi = Math.ceil(Math.max(...temps)) + 2;
  return (
    <Sparkline
      points={samples.map(h => [h.timestamp.getTime(), h.currentTemperature - lo])}
      max={hi - lo}
      width={width}
      height={72}
      tone='honey'
      label={t`Boiler temperature since the start, ${lo} to ${hi} °C`}
      className='mt-4 block'
    />
  );
}

function AutotuneProgress({ startedAt, duration }) {
  const { t } = useLingui();
  const desk = useIsDesktop();
  const [now, setNow] = useState(Date.now());
  useEffect(() => {
    const timer = setInterval(() => setNow(Date.now()), 1000);
    return () => clearInterval(timer);
  }, []);
  const elapsed = Math.max(0, Math.round((now - startedAt) / 1000));
  return (
    <div className='mt-3 flex flex-col items-center text-center' role='status'>
      <Numeral
        value={Number.isFinite(temperature.value) ? temperature.value : null}
        decimals={1}
        deg
        className='text-hero text-cream'
        label={t`Boiler temperature`}
      />
      <Ruler
        value={elapsed / duration}
        width={desk ? 300 : 220}
        label={<Numeral value={elapsed} unit='s' className='text-figure-sm text-latte' />}
        ariaLabel={t`${elapsed} of at most ${duration} seconds`}
        className='mt-8'
      />
      <TemperatureTrace since={startedAt} width={desk ? 420 : 300} />
      <Note className='mt-6 text-balance'>
        <Trans>
          Tuning the heater. The boiler heats at full power until its temperature curve bends, then
          the SIMC rule works out the PID gains. This usually takes 1 to 3 minutes.
        </Trans>
      </Note>
    </div>
  );
}

export function CalibrationTab({ form, commit }) {
  const { t } = useLingui();
  const apiService = useContext(ApiServiceContext);

  const [autotuneActive, setAutotuneActive] = useState(false);
  const [autotuneStartedAt, setAutotuneStartedAt] = useState(0);
  const [autotuneResult, setAutotuneResult] = useState(null);
  const [autotuneFailed, setAutotuneFailed] = useState(false);
  const [autotuneTime, setAutotuneTime] = useState(120);
  const [autotuneSamples, setAutotuneSamples] = useState(6);
  const [autotuneWattage, setAutotuneWattage] = useState(1360);

  const onStartAutotune = useCallback(() => {
    apiService.send({
      tp: 'req:autotune-start',
      time: autotuneTime,
      samples: autotuneSamples,
      wattage: autotuneWattage,
    });
    setAutotuneFailed(false);
    setAutotuneResult(null);
    setAutotuneStartedAt(Date.now());
    setAutotuneActive(true);
  }, [autotuneTime, autotuneSamples, autotuneWattage, apiService]);

  useEffect(() => {
    const resultListener = apiService.on('evt:autotune-result', msg => {
      setAutotuneActive(false);
      setAutotuneFailed(false);
      setAutotuneResult(msg.pid);
    });
    const failedListener = apiService.on('evt:autotune-failed', () => {
      setAutotuneActive(false);
      setAutotuneResult(null);
      setAutotuneFailed(true);
    });
    return () => {
      apiService.off('evt:autotune-result', resultListener);
      apiService.off('evt:autotune-failed', failedListener);
    };
  }, [apiService]);

  const invalid =
    autotuneTime < 30 ||
    autotuneTime > 300 ||
    autotuneSamples < 4 ||
    autotuneSamples > 20 ||
    autotuneWattage < 300 ||
    autotuneWattage > 1500;
  const idle = !autotuneActive && !autotuneResult && !autotuneFailed;

  return (
    <div className='desk:gap-12 flex flex-col gap-10'>
      <Section title={t`PID autotune`}>
        {autotuneActive && (
          <AutotuneProgress startedAt={autotuneStartedAt} duration={autotuneTime} />
        )}

        {autotuneResult && (
          <div role='status' className='text-center'>
            <Note className='mx-auto mt-1'>
              <Trans>Autotune finished and saved the new PID gains.</Trans>
            </Note>
            <Field label={t`New gains`} help={t`Kp, Ki, Kd`}>
              <span className='font-display text-figure-sm text-cream break-all'>
                {autotuneResult}
              </span>
            </Field>
            <Links>
              <TextLink onClick={() => setAutotuneResult(null)}>{t`Done`}</TextLink>
            </Links>
          </div>
        )}

        {autotuneFailed && (
          <div>
            <InlineNotice tone='error' className='mt-2'>
              <Trans>
                Autotune found no usable gains, so your PID settings are unchanged. Try a longer
                test, or start with a cold boiler.
              </Trans>
            </InlineNotice>
            <Links className='mt-6'>
              <TextLink onClick={() => setAutotuneFailed(false)}>{t`Try again`}</TextLink>
            </Links>
          </div>
        )}

        {idle && (
          <>
            <InlineNotice tone='warning' className='mt-1 mb-2'>
              <Trans>Let the boiler cool below 50 °C before you start.</Trans>
            </InlineNotice>
            <Field
              label={t`Test duration`}
              help={t`Upper limit for the test, 30 to 300 s. Most boilers settle within 60 to 120 s. Make it longer if autotune fails before it finds the peak slope.`}
            >
              {(id, helpId) => (
                <Input
                  id={id}
                  aria-describedby={helpId}
                  type='number'
                  inputMode='numeric'
                  unit='s'
                  min='30'
                  max='300'
                  placeholder='120'
                  invalid={autotuneTime < 30 || autotuneTime > 300}
                  value={autotuneTime}
                  onInput={e => setAutotuneTime(Number.parseInt(e.currentTarget.value, 10) || 0)}
                />
              )}
            </Field>
            <Field
              label={t`Slope window`}
              help={t`Samples used to estimate the slope, 4 to 20. More smooths sensor steps but reacts later. 6 works for most machines.`}
            >
              {(id, helpId) => (
                <Input
                  id={id}
                  aria-describedby={helpId}
                  type='number'
                  inputMode='numeric'
                  min='4'
                  max='20'
                  placeholder='6'
                  invalid={autotuneSamples < 4 || autotuneSamples > 20}
                  value={autotuneSamples}
                  onInput={e => setAutotuneSamples(Number.parseInt(e.currentTarget.value, 10) || 4)}
                />
              )}
            </Field>
            <Field
              label={t`Heater power`}
              help={t`300 to 1500 W. For example Gaggia Classic 1360 W, Rancilio Silvia 950 W (120 V) or 1100 W (230 V).`}
            >
              {(id, helpId) => (
                <Input
                  id={id}
                  aria-describedby={helpId}
                  type='number'
                  inputMode='numeric'
                  unit='W'
                  min='300'
                  max='1500'
                  placeholder='1360'
                  invalid={autotuneWattage < 300 || autotuneWattage > 1500}
                  value={autotuneWattage}
                  onInput={e => setAutotuneWattage(Number.parseInt(e.currentTarget.value, 10) || 0)}
                />
              )}
            </Field>
            <Links className='mt-6'>
              <Capsule kind='glass' disabled={invalid} onClick={onStartAutotune}>
                {t`Start autotune`}
              </Capsule>
            </Links>
          </>
        )}
      </Section>

      <Section title={t`Pump flow calibration`}>
        <PumpFlowCalibration
          currentCoeffs={form.pumpModelCoeffs}
          onApplied={coeffs => commit('pumpModelCoeffs', coeffs)}
        />
      </Section>
    </div>
  );
}
