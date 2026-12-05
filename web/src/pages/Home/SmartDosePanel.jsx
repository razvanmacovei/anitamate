import { useContext, useState } from 'preact/hooks';
import { useLingui } from '@lingui/react/macro';
import { ApiServiceContext, updateSettingsCache } from '../../services/ApiService.js';
import { saveSmartDoseSetting } from '../../utils/smartDoseSettings.js';
import { Choice, InlineNotice, Numeral, Stepper, TextLink } from '../../ui/index.js';

// Which scale readings to show, and as what (same rules as components/SmartDoseControl.jsx).
function measurementsOf(dose, owner, active) {
  const cup = dose.cupConfigured ? dose.cup : null;
  const portafilter = dose.portafilterConfigured ? dose.portafilter : null;
  let list;
  if (cup && portafilter && cup.source !== portafilter.source) {
    list = [
      ['cup', cup],
      ['portafilter', portafilter],
    ];
  } else if (cup && portafilter) {
    const accessory = active ? owner : dose.mode === 'automatic' ? 'shared' : dose.mode;
    list = [
      [
        accessory,
        accessory === 'portafilter'
          ? portafilter
          : { ...cup, portafilterCalibration: portafilter.calibration },
      ],
    ];
  } else if (portafilter) {
    list = [['portafilter', portafilter]];
  } else {
    list = cup ? [['cup', cup]] : [['manual', dose.manual]];
  }
  if (dose.manual && !list.some(([, m]) => m?.source === dose.manualSource)) {
    list.push(['manual', dose.manual]);
  }
  return list;
}

function Measurement({ accessory, measurement, active, phase }) {
  const { t } = useLingui();
  const portafilter = accessory === 'portafilter';
  const shared = accessory === 'shared';
  const manual = accessory === 'manual';
  const connected = !!measurement?.connected;
  const pfCalibration = portafilter
    ? measurement?.calibration
    : measurement?.portafilterCalibration;
  const calculatedWeight = measurement?.gross - pfCalibration;
  const calculated =
    (portafilter || shared) &&
    ((active && portafilter) || (calculatedWeight >= 5 && calculatedWeight <= 40));
  let weight = calculated
    ? calculatedWeight
    : active && !portafilter && !shared
      ? measurement?.weight
      : measurement?.raw;
  const detectingCup = active && !portafilter && !shared && phase === 'taring';
  if (!connected || weight < 0 || detectingCup) weight = null;

  const name = portafilter
    ? t`Portafilter`
    : shared
      ? t`Dosing scale`
      : manual
        ? t`Manual dosing`
        : t`Dosing cup`;
  const source = measurement?.source === 'hardware' ? t`Hardware scale` : t`Bluetooth scale`;
  const reading = !connected
    ? t`unavailable`
    : detectingCup
      ? t`taring`
      : calculated
        ? t`calculated dose`
        : active && !portafilter && !shared
          ? t`net weight`
          : t`gross weight`;

  return (
    <div className='border-hair flex items-baseline justify-between gap-4 border-b py-3 last:border-b-0'>
      <div className='min-w-0'>
        <div className='text-body text-cream'>
          {name}
          {active && <span className='text-honey'> {t`in use`}</span>}
        </div>
        <div className='text-small text-latte'>
          {source}, {reading}
          {portafilter && connected && Number.isFinite(measurement?.calibration) && (
            <>, {t`portafilter ${measurement.calibration.toFixed(1)} g`}</>
          )}
        </div>
      </div>
      <Numeral
        value={Number.isFinite(weight) ? weight : null}
        decimals={1}
        unit='g'
        className='text-figure text-cream shrink-0'
      />
    </div>
  );
}

/**
 * Smart Dose on the dashboard (was the "Smart Dosing" card): the readings of the dosing cup and
 * portafilter, the dose of the current profile with a stepper, the dosing mode, and the action that
 * takes the scale weight as the dose. Same requests as before: req:smart-dose:set / adjust and the
 * smartDoseMode setting.
 */
export function SmartDosePanel({ dose, className = '' }) {
  const { t } = useLingui();
  const api = useContext(ApiServiceContext);
  const [error, setError] = useState('');
  const [busy, setBusy] = useState(false);
  if (!dose?.enabled) return null;

  const capture = async () => {
    setBusy(true);
    try {
      const res = await api.request({ tp: 'req:smart-dose:set' });
      setError(res.ok ? '' : t`The weight changed. Wait for a steady dose and try again.`);
    } catch {
      setError(t`The dose could not be set. Check the connection.`);
    } finally {
      setBusy(false);
    }
  };
  const adjust = async direction => {
    setBusy(true);
    setError('');
    try {
      const res = await api.request({ tp: 'req:smart-dose:adjust', direction });
      if (!res.ok)
        setError(t`The dose can change from 5 to 40 g while the machine is idle in Brew.`);
    } catch {
      setError(t`The dose could not be changed. Check the connection.`);
    } finally {
      setBusy(false);
    }
  };
  const chooseMode = async mode => {
    setBusy(true);
    try {
      updateSettingsCache(await saveSmartDoseSetting('smartDoseMode', mode));
      setError('');
    } catch {
      setError(t`The dosing mode could not be changed.`);
    } finally {
      setBusy(false);
    }
  };

  const owner = dose.owner || 'none';
  const active = owner !== 'none';
  const measurements = measurementsOf(dose, owner, active);
  const cycleStatus =
    dose.phase === 'taring'
      ? t`Taring the dosing cup`
      : dose.phase === 'removing'
        ? t`Recording the dose`
        : owner === 'cup'
          ? t`Filling the dosing cup`
          : dose.stable
            ? t`The portafilter dose is ready`
            : t`Measuring the portafilter`;
  const status = active
    ? cycleStatus
    : dose.available
      ? t`Use the scale weight as the dose`
      : !measurements.some(([, m]) => m?.connected)
        ? t`The scale is not available`
        : !dose.automagic
          ? t`Manual dosing`
          : t`Ready to measure`;
  const showModes = dose.cupConfigured && dose.portafilterConfigured && !dose.automaticAvailable;

  return (
    <section className={className} aria-label={t`Smart Dose`}>
      <div className='flex flex-col items-center gap-1 text-center'>
        <h2 className='text-section font-display text-cream'>{t`Dose`}</h2>
        {dose.automagic && (
          <span className='text-small text-latte'>
            {active ? t`Automagic is running` : t`Automagic is on`}
          </span>
        )}
      </div>
      {showModes && (
        <Choice
          className='mt-5'
          ariaLabel={t`Dosing mode`}
          value={dose.mode}
          onChange={chooseMode}
          items={[
            {
              value: 'cup',
              label: t`Dosing cup`,
              disabled: busy || !dose.cupConfigured,
            },
            {
              value: 'automatic',
              label: t`Automatic`,
              disabled: busy || !dose.automaticAvailable,
            },
            {
              value: 'portafilter',
              label: t`Portafilter`,
              disabled: busy || !dose.portafilterConfigured,
            },
          ]}
        />
      )}
      {dose.automagic && !dose.cupConfigured && !dose.portafilterConfigured && (
        <p className='text-body text-latte mt-3 text-center'>{t`Calibrate an accessory to use Automagic.`}</p>
      )}
      <div className='mt-3'>
        {measurements.map(([accessory, measurement]) => (
          <Measurement
            key={accessory}
            accessory={accessory}
            measurement={measurement}
            active={owner === accessory}
            phase={dose.phase}
          />
        ))}
      </div>
      <div className='mt-6 flex flex-col items-center gap-2'>
        <span className='text-small text-latte'>{t`Dose for this profile`}</span>
        <Stepper
          value={dose.doseIn > 0 ? dose.doseIn : null}
          unit='g'
          decimals={1}
          min={5}
          max={40}
          disabled={busy || !dose.adjustable}
          onDecrement={() => adjust(-1)}
          onIncrement={() => adjust(1)}
          decrementLabel={t`Lower the dose by half a gram`}
          incrementLabel={t`Raise the dose by half a gram`}
        />
      </div>
      <div className='mt-6 flex flex-col items-center gap-1 text-center'>
        {dose.available && !busy ? (
          <TextLink tone='cream' onClick={capture}>
            {status}
          </TextLink>
        ) : (
          <span className='text-small text-latte' aria-live='polite'>
            {busy ? t`Saving` : status}
          </span>
        )}
        {active && (
          <span className='text-small text-latte'>{t`The dose is taken when you lift it off`}</span>
        )}
      </div>
      {error && (
        <InlineNotice tone='error' className='mt-4 justify-center'>
          {error}
        </InlineNotice>
      )}
    </section>
  );
}
