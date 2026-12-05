import { useCallback, useContext, useEffect, useState } from 'preact/hooks';
import { computed } from '@preact/signals';
import { Trans, useLingui } from '@lingui/react/macro';
import { isProfileFieldLocked } from '../../../utils/machineProfiles.js';
import { validateTankCalibration } from '../../../utils/waterLevel.js';
import { ApiServiceContext, machine } from '../../../services/ApiService.js';
import { Field, Input, Select, Toggle } from '../../../ui/Field.jsx';
import { TextLink } from '../../../ui/Controls.jsx';
import { Numeral } from '../../../ui/Numeral.jsx';
import { InlineNotice } from '../../../ui/States.jsx';
import { MachineProfileControl } from '../../../ui/settings/MachineProfileControl.jsx';
import { MachineProfileFields } from '../../../ui/settings/MachineProfileFields.jsx';
import { DraftInput, Links, Note, Range, Section } from '../../../ui/settings/parts.jsx';
import { PhysicalButtonsSection } from './PhysicalButtonsSection.jsx';
import { HeaterCoordinationSection } from './HeaterCoordinationSection.jsx';
import { CleaningSection } from './CleaningSection.jsx';

const gearpumpAddon = computed(() => machine.value.capabilities.gearpumpAddon);
const ledControl = computed(() => machine.value.capabilities.ledControl);
const pressureAvailable = computed(() => machine.value.capabilities.pressure);
const tofDistance = computed(() => machine.value.status.tofDistance);
const hardwareScaleAvailable = computed(() => !!machine.value.capabilities.hardwareScale);
const status = computed(() => machine.value.status);

/** A settings fieldset that greys out while a machine configuration owns its values. */
function Locked({ locked, children }) {
  return (
    <fieldset disabled={locked} className='m-0 min-w-0 border-0 p-0'>
      {children}
    </fieldset>
  );
}

function ColorField({ name, label, value, fallback, set }) {
  const color = value || fallback;
  return (
    <Field label={label}>
      {id => (
        <span className='am-box relative w-[140px] gap-3 pl-3'>
          <span
            aria-hidden='true'
            className='h-5 w-5 flex-none rounded-full'
            style={{ backgroundColor: color }}
          />
          <span className='text-cream text-small font-sans uppercase'>{color}</span>
          <input
            id={id}
            name={name}
            type='color'
            className='absolute inset-0 h-full w-full cursor-pointer opacity-0'
            value={color}
            onInput={e => set(name, e.currentTarget.value)}
          />
        </span>
      )}
    </Field>
  );
}

function TankDistanceField({ name, label, value, error, set }) {
  const { t } = useLingui();
  const distance = tofDistance.value;
  const id = `st-${name}`;

  // Feeds the rule into native form validation so a plain Save is blocked with the same message.
  useEffect(() => {
    document.getElementById(id)?.setCustomValidity(error || '');
  }, [error, id]);

  return (
    <Field id={id} label={label} error={error}>
      {(fieldId, helpId) => (
        <>
          <TextLink disabled={!distance} onClick={() => set(name, distance)}>
            {distance ? t`Use ${distance} mm` : t`No reading`}
          </TextLink>
          <Input
            id={fieldId}
            name={name}
            aria-describedby={helpId}
            type='number'
            inputMode='numeric'
            unit='mm'
            width={140}
            placeholder='16'
            required
            min='0'
            step='1'
            invalid={!!error}
            value={value ?? ''}
            onInput={e => set(name, e.currentTarget.value)}
          />
        </>
      )}
    </Field>
  );
}

function HardwareScaleSection({ form, set, setFields }) {
  const { t } = useLingui();
  const apiService = useContext(ApiServiceContext);
  const [calibrationWeight, setCalibrationWeight] = useState('');
  const [calibrationError, setCalibrationError] = useState('');
  const s = status.value || {};

  const tareScale = useCallback(() => {
    apiService.send({ tp: 'req:scale:tare' });
  }, [apiService]);

  const changeSampleRate = event => {
    const sampleRate = Number.parseInt(event.currentTarget.value, 10) === 80 ? 80 : 10;
    const defaultAlpha = sampleRate === 80 ? '0.40' : '0.80';
    setFields({
      hardwareScaleSampleRateSps: sampleRate,
      hardwareScaleIdleAlpha: defaultAlpha,
      hardwareScaleActiveAlpha: defaultAlpha,
    });
  };

  const calibrateLoadCell = cellNumber => {
    const measuredWeight =
      cellNumber === 1 ? s.hardwareScaleCell1Weight : s.hardwareScaleCell2Weight;
    const measurementValid =
      cellNumber === 1 ? s.hardwareScaleCell1Valid : s.hardwareScaleCell2Valid;
    const actualWeight = Number.parseFloat(calibrationWeight);
    if (
      !measurementValid ||
      !Number.isFinite(measuredWeight) ||
      Math.abs(measuredWeight) < 0.01 ||
      !Number.isFinite(actualWeight) ||
      actualWeight <= 0
    ) {
      setCalibrationError(
        t`Make sure the scale shows a weight and enter the weight of the calibration object.`,
      );
      return;
    }
    const currentFactor =
      cellNumber === 1
        ? Number.parseFloat(form.scaleFactor1) || 1
        : Number.parseFloat(form.scaleFactor2) || 1;
    const newFactor = (measuredWeight * currentFactor) / actualWeight;
    set(`scaleFactor${cellNumber}`, newFactor.toFixed(2));
    setCalibrationWeight('');
    setCalibrationError('');
  };

  const cell = n => {
    const valid = n === 1 ? s.hardwareScaleCell1Valid : s.hardwareScaleCell2Valid;
    const weight = n === 1 ? s.hardwareScaleCell1Weight : s.hardwareScaleCell2Weight;
    const name = `scaleFactor${n}`;
    return (
      <Field
        key={n}
        label={n === 1 ? t`Load cell 1 factor` : t`Load cell 2 factor`}
        help={
          valid && Number.isFinite(weight)
            ? t`Reads ${weight.toFixed(1)} g now`
            : t`Unavailable or not calibrated`
        }
      >
        {(id, helpId) => (
          <Input
            id={id}
            name={name}
            aria-describedby={helpId}
            type='number'
            inputMode='decimal'
            width={140}
            min='-50000'
            max='50000'
            step='0.01'
            value={form[name] ?? ''}
            onInput={e => set(name, e.currentTarget.value)}
          />
        )}
      </Field>
    );
  };

  return (
    <Section
      title={t`Hardware scale`}
      help={t`Set how the built-in scale samples and smooths, then tare and calibrate each load cell.`}
    >
      <Field
        label={t`HX711 sample rate`}
        help={t`Must match the RATE jumper on the HX711 board. This does not switch the jumper.`}
      >
        {(id, helpId) => (
          <Select
            id={id}
            name='hardwareScaleSampleRateSps'
            aria-describedby={helpId}
            width={140}
            value={form.hardwareScaleSampleRateSps || 10}
            onChange={changeSampleRate}
          >
            <option value='10'>10 SPS</option>
            <option value='80'>80 SPS</option>
          </Select>
        )}
      </Field>
      <Field label={t`Idle smoothing`} help={t`Filter alpha, 0.05 to 1`}>
        {(id, helpId) => (
          <Input
            id={id}
            name='hardwareScaleIdleAlpha'
            aria-describedby={helpId}
            type='number'
            inputMode='decimal'
            width={140}
            min='0.05'
            max='1'
            step='0.01'
            value={form.hardwareScaleIdleAlpha ?? ''}
            onInput={e => set('hardwareScaleIdleAlpha', e.currentTarget.value)}
          />
        )}
      </Field>
      <Field label={t`Brewing smoothing`} help={t`Filter alpha, 0.05 to 1`}>
        {(id, helpId) => (
          <Input
            id={id}
            name='hardwareScaleActiveAlpha'
            aria-describedby={helpId}
            type='number'
            inputMode='decimal'
            width={140}
            min='0.05'
            max='1'
            step='0.01'
            value={form.hardwareScaleActiveAlpha ?? ''}
            onInput={e => set('hardwareScaleActiveAlpha', e.currentTarget.value)}
          />
        )}
      </Field>
      <Note className='mx-auto pb-2 text-center'>
        <Trans>
          A larger alpha reacts faster with less smoothing, a smaller one is smoother but slower.
          The same alpha acts faster at 80 SPS because it is applied more often. Changing the sample
          rate resets both to 0.80 at 10 SPS or 0.40 at 80 SPS.
        </Trans>
      </Note>
      <Field
        label={t`Weight now`}
        help={t`Tare the scale, then place a known weight and calibrate each load cell.`}
      >
        <TextLink onClick={tareScale}>{t`Tare`}</TextLink>
        <Numeral
          value={Number.isFinite(s.currentWeight) ? s.currentWeight : 0}
          decimals={1}
          unit='g'
          className='text-figure text-cream'
        />
      </Field>
      <Field label={t`Calibration object`} help={t`Its actual weight`}>
        {(id, helpId) => (
          <Input
            id={id}
            aria-describedby={helpId}
            type='number'
            inputMode='decimal'
            unit='g'
            width={140}
            placeholder='100.0'
            min='0.1'
            step='0.1'
            value={calibrationWeight}
            onInput={e => setCalibrationWeight(e.currentTarget.value)}
          />
        )}
      </Field>
      <Links className='pb-2'>
        <TextLink
          disabled={!s.hardwareScaleCell1Valid || !calibrationWeight}
          onClick={() => calibrateLoadCell(1)}
        >
          {t`Calibrate load cell 1`}
        </TextLink>
        <TextLink
          disabled={!s.hardwareScaleCell2Valid || !calibrationWeight}
          onClick={() => calibrateLoadCell(2)}
        >
          {t`Calibrate load cell 2`}
        </TextLink>
      </Links>
      {calibrationError && (
        <InlineNotice tone='error' className='py-2'>
          {calibrationError}
        </InlineNotice>
      )}
      {cell(1)}
      {cell(2)}
    </Section>
  );
}

export function MachineTab({ form, set, setFields, commit, profiles = [] }) {
  const { t } = useLingui();
  const caps = machine.value.capabilities;
  const locked = !!form.machineProfileSelection;
  const pressure = pressureAvailable.value;

  const tankErrors = validateTankCalibration(form.emptyTankDistance, form.fullTankDistance);
  const tankErrorMessages = {
    invalid: t`Enter a whole number of millimetres, 0 or more.`,
    order: t`Must be larger than the distance to the fill line.`,
  };
  const extBrightness = Number(form.sunriseExtBrightness ?? 0);

  return (
    <div className='desk:gap-12 flex flex-col gap-10'>
      <Section title={t`Machine configuration`}>
        <MachineProfileControl formData={form} setFields={setFields} />
      </Section>

      <Section
        title={t`Heating and pump`}
        help={
          locked ? t`Set by the machine configuration. Choose Custom above to edit them.` : null
        }
      >
        <Field label={t`Steam temperature`} help={t`Default when steam starts`}>
          {(id, helpId) => (
            <Input
              id={id}
              name='targetSteamTemp'
              aria-describedby={helpId}
              disabled={isProfileFieldLocked(form, 'targetSteamTemp')}
              type='number'
              inputMode='numeric'
              unit='°C'
              placeholder='135'
              value={form.targetSteamTemp ?? ''}
              onInput={e => set('targetSteamTemp', e.currentTarget.value)}
            />
          )}
        </Field>
        {!caps.dualBoiler && (
          <Field label={t`Water temperature`} help={t`Default for hot water`}>
            {(id, helpId) => (
              <Input
                id={id}
                name='targetWaterTemp'
                aria-describedby={helpId}
                type='number'
                inputMode='numeric'
                unit='°C'
                placeholder='80'
                value={form.targetWaterTemp ?? ''}
                onInput={e => set('targetWaterTemp', e.currentTarget.value)}
              />
            )}
          </Field>
        )}
        <Locked locked={locked}>
          <Field label={caps.dualBoiler ? t`Brew PID gains` : t`PID gains`} help={t`Kp, Ki, Kd`}>
            {(id, helpId) => (
              <Input
                id={id}
                name='pid'
                aria-describedby={helpId}
                type='text'
                inputMode='decimal'
                width={240}
                placeholder='2.0, 0.1, 0.01'
                value={form.pid ?? ''}
                onInput={e => set('pid', e.currentTarget.value)}
              />
            )}
          </Field>
          {caps.dualBoiler && (
            <Field label={t`Steam PID gains`} help={t`Kp, Ki, Kd`}>
              {(id, helpId) => (
                <Input
                  id={id}
                  name='steamPid'
                  aria-describedby={helpId}
                  type='text'
                  inputMode='decimal'
                  width={240}
                  value={form.steamPid ?? ''}
                  onInput={e => set('steamPid', e.currentTarget.value)}
                />
              )}
            </Field>
          )}
          <Field label={t`Thermal feedforward`} help={t`Kff. Set to 0 to turn it off.`}>
            {(id, helpId) => (
              <Input
                id={id}
                name='kf'
                aria-describedby={helpId}
                type='number'
                inputMode='decimal'
                step='0.001'
                placeholder='0.600'
                value={form.kf ?? ''}
                onInput={e => set('kf', e.currentTarget.value)}
              />
            )}
          </Field>
          <Field label={t`Pump flow coefficients`} help={t`Flow at 1 bar and at 9 bar`}>
            {(id, helpId) => (
              <Input
                id={id}
                name='pumpModelCoeffs'
                aria-describedby={helpId}
                type='text'
                inputMode='decimal'
                width={240}
                placeholder='10.205,5.521'
                value={form.pumpModelCoeffs ?? ''}
                onInput={e => set('pumpModelCoeffs', e.currentTarget.value)}
              />
            )}
          </Field>
          {!caps.dualBoiler && (
            <Field
              label={t`Steam pump assist`}
              help={
                pressure
                  ? t`Millilitres per second pumped into the boiler while steaming`
                  : t`Pump power while steaming`
              }
            >
              {(id, helpId) => (
                <DraftInput
                  id={id}
                  name='steamPumpPercentage'
                  aria-describedby={helpId}
                  type='number'
                  inputMode='decimal'
                  step='0.1'
                  unit={pressure ? 'ml/s' : '%'}
                  placeholder='0.0'
                  value={String(form.steamPumpPercentage / (pressure ? 10 : 1))}
                  onCommit={text =>
                    set('steamPumpPercentage', (parseFloat(text) * (pressure ? 10 : 1)).toFixed(0))
                  }
                />
              )}
            </Field>
          )}
          {pressure && !caps.dualBoiler && (
            <Field
              label={t`Pump assist cutoff`}
              help={t`The assist stops above this pressure, so the pump only runs while steam flows.`}
            >
              {(id, helpId) => (
                <Input
                  id={id}
                  name='steamPumpCutoff'
                  aria-describedby={helpId}
                  type='number'
                  step='any'
                  inputMode='decimal'
                  unit='bar'
                  placeholder='0.0'
                  value={form.steamPumpCutoff ?? ''}
                  onInput={e => set('steamPumpCutoff', e.currentTarget.value)}
                />
              )}
            </Field>
          )}
          {!caps.dualBoiler && (
            <Field label={t`Alt relay (SSR2)`}>
              {id => (
                <Select
                  id={id}
                  name='altRelayFunction'
                  width={240}
                  value={form.altRelayFunction ?? 1}
                  onChange={e => set('altRelayFunction', e.currentTarget.value)}
                >
                  <option value={0}>{t({ message: 'None', context: 'relay function' })}</option>
                  <option value={1}>{t({ message: 'Grind', context: 'relay function' })}</option>
                  <option value={2} disabled>
                    {t`Steam boiler (coming later)`}
                  </option>
                </Select>
              )}
            </Field>
          )}
        </Locked>
      </Section>

      <Section
        title={t`Sensors`}
        help={
          locked ? t`Set by the machine configuration. Choose Custom above to edit them.` : null
        }
      >
        <Locked locked={locked}>
          <Field label={t`Temperature offset`}>
            {id => (
              <Input
                id={id}
                name='temperatureOffset'
                type='number'
                step='any'
                inputMode='decimal'
                unit='°C'
                placeholder='0'
                value={form.temperatureOffset ?? ''}
                onInput={e => set('temperatureOffset', e.currentTarget.value)}
              />
            )}
          </Field>
          {pressure && (
            <Field label={t`Pressure sensor rating`} help={t`The bar rating of the sensor`}>
              {(id, helpId) => (
                <Input
                  id={id}
                  name='pressureScaling'
                  aria-describedby={helpId}
                  type='number'
                  step='any'
                  inputMode='decimal'
                  unit='bar'
                  placeholder='0.0'
                  value={form.pressureScaling ?? ''}
                  onInput={e => set('pressureScaling', e.currentTarget.value)}
                />
              )}
            </Field>
          )}
          {pressure && (
            <Field
              label={t`Pressure offset`}
              help={t`Cracking pressure of a group head mushroom valve, for example 4.0 on DeLonghi machines. Subtracted from readings and added to targets only while brewing. Leave at 0.0 for a 3-way solenoid.`}
            >
              {(id, helpId) => (
                <Input
                  id={id}
                  name='pressureOffset'
                  aria-describedby={helpId}
                  type='number'
                  step='any'
                  inputMode='decimal'
                  unit='bar'
                  placeholder='0.0'
                  value={form.pressureOffset ?? ''}
                  onInput={e => set('pressureOffset', e.currentTarget.value)}
                />
              )}
            </Field>
          )}
        </Locked>
      </Section>

      {gearpumpAddon.value && (
        <Section
          title={t`Gear pump`}
          help={t`The BLDC pump add-on is installed. These values change how the pump is driven.`}
        >
          {[
            ['commutationGain', t`Commutation gain`],
            ['convergenceGain', t`Convergence gain`],
            ['integralGain', t`Integral gain`],
          ].map(([name, label]) => (
            <Field key={name} label={label}>
              {id => (
                <Input
                  id={id}
                  name={name}
                  type='number'
                  inputMode='decimal'
                  min='0'
                  max='100'
                  step='any'
                  placeholder='0'
                  value={form[name]?.toString() ?? ''}
                  onInput={e => set(name, e.currentTarget.value)}
                />
              )}
            </Field>
          ))}
          <Field label={t`Maximum pump power`} help={t`0 to 1`}>
            {(id, helpId) => (
              <Input
                id={id}
                name='maxPumpPower'
                aria-describedby={helpId}
                type='number'
                inputMode='decimal'
                min='0'
                max='1'
                step='any'
                placeholder='0'
                value={form.maxPumpPower?.toString() ?? ''}
                onInput={e => set('maxPumpPower', e.currentTarget.value)}
              />
            )}
          </Field>
          <Field
            label={t`Pump slip coefficients`}
            help={t`Pressure polynomial a, b, c, d for internal leakage of vane and gear pumps. Leave at 0,0,0,0 if not calibrated.`}
          >
            {(id, helpId) => (
              <Input
                id={id}
                name='pumpSlipCoeffs'
                aria-describedby={helpId}
                type='text'
                inputMode='decimal'
                width={240}
                placeholder='0,0,0,0'
                value={form.pumpSlipCoeffs ?? ''}
                onInput={e => set('pumpSlipCoeffs', e.currentTarget.value)}
              />
            )}
          </Field>
        </Section>
      )}

      {caps.dualBoiler && (
        <Section title={t`Dual boiler hardware`}>
          <MachineProfileFields formData={form} setFields={setFields} hardwareOnly />
          <Locked locked={locked}>
            <HeaterCoordinationSection form={form} set={set} />
          </Locked>
        </Section>
      )}

      <PhysicalButtonsSection form={form} set={set} profiles={profiles} />

      {hardwareScaleAvailable.value && (
        <HardwareScaleSection form={form} set={set} setFields={setFields} />
      )}

      {ledControl.value && (
        <Section title={t`Alba`}>
          {caps.dualBoiler && (
            <Field
              label={t`Reservoir refill interlock`}
              help={
                form.tankLevelEnabled
                  ? t`The physical reservoir sensor takes priority.`
                  : t`Blocks steam boiler refills when Alba reports a low reservoir or no reading. Leave off without a reservoir distance sensor.`
              }
            >
              {id => (
                <Toggle
                  id={id}
                  checked={!!form.albaRefillInterlock}
                  disabled={!!form.tankLevelEnabled}
                  onChange={value => set('albaRefillInterlock', value)}
                />
              )}
            </Field>
          )}
          <TankDistanceField
            name='emptyTankDistance'
            label={t`Sensor to tank bottom`}
            value={form.emptyTankDistance}
            error={tankErrorMessages[tankErrors.empty]}
            set={set}
          />
          <TankDistanceField
            name='fullTankDistance'
            label={t`Sensor to fill line`}
            value={form.fullTankDistance}
            error={tankErrorMessages[tankErrors.full]}
            set={set}
          />
          <ColorField
            name='sunriseIdle'
            label={t`Idle colour`}
            value={form.sunriseIdle}
            fallback='#00ffff'
            set={set}
          />
          <ColorField
            name='sunriseActive'
            label={t`Brewing colour`}
            value={form.sunriseActive}
            fallback='#0000ff'
            set={set}
          />
          <ColorField
            name='sunriseFinished'
            label={t`Finished colour`}
            value={form.sunriseFinished}
            fallback='#00ff00'
            set={set}
          />
          <ColorField
            name='sunriseError'
            label={t`Error colour`}
            value={form.sunriseError}
            fallback='#ff0000'
            set={set}
          />
          <Field label={t`External LED brightness`}>
            {id => (
              <Range
                id={id}
                name='sunriseExtBrightness'
                min={0}
                max={255}
                value={extBrightness}
                figure={Number(((extBrightness / 255) * 100).toFixed(0))}
                unit='%'
                onInput={value => set('sunriseExtBrightness', value)}
              />
            )}
          </Field>
        </Section>
      )}

      <CleaningSection form={form} set={set} commit={commit} />
    </div>
  );
}
