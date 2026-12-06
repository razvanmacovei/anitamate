import { useState } from 'preact/hooks';
import { useLingui } from '@lingui/react/macro';
import {
  PROFILE_FIELDS,
  profileSupported,
  isProfileFieldLocked,
} from '../../utils/machineProfiles.js';
import { Field, Select, Toggle } from '../Field.jsx';
import { DraftInput, Note, Range } from './parts.jsx';

const LIGHT_FIELDS = [
  'systemLedFunction',
  'baristaLedFunction',
  'systemLedBrightness',
  'baristaLedBrightness',
  'systemLedMinBrightness',
  'baristaLedMinBrightness',
  'systemLedCycleTimeMs',
  'baristaLedCycleTimeMs',
];

const RESISTANCE_FIELDS = [
  'ntcBrewNominalResistance',
  'ntcBrewSeriesResistance',
  'ntcSteamNominalResistance',
  'ntcSteamSeriesResistance',
];

const pct = value => Math.round((value * 100) / 255);

function ResistanceControl({ value, field, presets, disabled, onChange }) {
  const { t } = useLingui();
  const [custom, setCustom] = useState(false);
  const showCustom = custom || !presets.includes(value);
  return (
    <Field label={field.label.replace('(Ω)', '(kΩ)')}>
      {id => (
        <>
          {showCustom && (
            <DraftInput
              aria-label={t`Custom resistance`}
              type='number'
              inputMode='decimal'
              unit='kΩ'
              width={140}
              value={value === undefined ? '' : value / 1000}
              min={field.min / 1000}
              max={field.max / 1000}
              step='any'
              disabled={disabled}
              onCommit={text => onChange(text === '' ? undefined : Number(text) * 1000)}
            />
          )}
          <Select
            id={id}
            width={140}
            value={showCustom ? 'custom' : value}
            disabled={disabled}
            onChange={event => {
              const selected = event.currentTarget.value;
              setCustom(selected === 'custom');
              if (selected !== 'custom') onChange(Number(selected));
            }}
          >
            {presets.map(resistance => (
              <option key={resistance} value={resistance}>
                {resistance / 1000} kΩ
              </option>
            ))}
            <option value='custom'>{t`Custom`}</option>
          </Select>
        </>
      )}
    </Field>
  );
}

/**
 * Machine-profile fields edited as settings rows (dual boiler hardware, lights, NTC sensors).
 * Same filtering and value handling as the previous component; only the markup changed.
 */
export function MachineProfileFields({ formData, setFields, hardwareOnly = false }) {
  const { t } = useLingui();
  const caps = formData.machineProfileCapabilities || {};
  const inHardwareSection = (key, field) => field.hardware || key === 'heaterHandoverMs';
  const fields = Object.entries(PROFILE_FIELDS).filter(
    ([key, field]) =>
      (!hardwareOnly || inHardwareSection(key, field)) &&
      !(key === 'targetWaterTemp' && caps.dualBoiler) &&
      profileSupported(key, caps, true) &&
      (formData[key] !== undefined || field.hardware),
  );
  const hardware = fields.filter(([key, field]) => inHardwareSection(key, field));
  const ordinary = fields.filter(([key, field]) => !inHardwareSection(key, field));
  const toggles = hardware.filter(([, field]) => field.type === 'boolean');
  const defaults = hardware.filter(([key]) => key === 'defaultSteamMode');
  const lights = hardware.filter(
    ([key]) => key === 'systemLedFunction' || key === 'baristaLedFunction',
  );
  const advanced = hardware.filter(
    ([key, field]) =>
      field.type !== 'boolean' && !LIGHT_FIELDS.includes(key) && key !== 'defaultSteamMode',
  );

  const renderField = ([key, field]) => {
    const supported = profileSupported(key, caps, !!formData.machineHardwareConfiguration);
    const disabled = isProfileFieldLocked(formData, key) || !supported;
    if (RESISTANCE_FIELDS.includes(key)) {
      return (
        <ResistanceControl
          key={`${key}:${formData.machineProfileSelection || 'custom'}`}
          value={formData[key]}
          field={field}
          presets={key.includes('Nominal') ? [10000, 25000, 50000, 100000] : [10000, 1000]}
          disabled={disabled}
          onChange={value => setFields({ [key]: value })}
        />
      );
    }
    if (field.type === 'boolean') {
      return (
        <Field key={key} label={field.label}>
          {id => (
            <Toggle
              id={id}
              checked={!!formData[key]}
              disabled={disabled}
              onChange={value => setFields({ [key]: value })}
            />
          )}
        </Field>
      );
    }
    return (
      <Field key={key} label={field.label}>
        {id =>
          field.options ? (
            <Select
              id={id}
              width={240}
              value={formData[key]}
              disabled={disabled}
              onChange={event => setFields({ [key]: Number(event.currentTarget.value) })}
            >
              {(field.values
                ? field.values.map(value => [value, field.options[value]])
                : Object.entries(field.options)
              ).map(([value, label]) => (
                <option key={value} value={value}>
                  {label}
                </option>
              ))}
            </Select>
          ) : (
            <DraftInput
              id={id}
              type={field.type === 'csv' ? 'text' : 'number'}
              inputMode={field.type === 'csv' ? 'text' : 'decimal'}
              width={field.type === 'csv' ? 240 : 140}
              value={key === 'pid' ? `${formData.pid},${formData.kf}` : (formData[key] ?? '')}
              min={field.min}
              max={field.max}
              step={field.type === 'integer' ? 1 : 'any'}
              disabled={disabled}
              onCommit={value => {
                if (key === 'pid') {
                  const parts = value.split(',');
                  setFields({ pid: parts.slice(0, 3).join(','), kf: parts[3] ?? '0' });
                } else {
                  setFields({
                    [key]: field.type === 'csv' ? value : value === '' ? undefined : Number(value),
                  });
                }
              }}
            />
          )
        }
      </Field>
    );
  };

  return (
    <div>
      {ordinary.map(renderField)}
      {hardware.length > 0 && (
        <>
          <Note className='py-2'>
            {formData.machineHardwareConfiguration
              ? t`These need a controller restart.`
              : t`These need a controller restart and hardware configuration support.`}
          </Note>
          {toggles.map(renderField)}
          {lights.map(([key, field]) => {
            const brightnessKey = key.replace('Function', 'Brightness');
            const brightness = formData[brightnessKey] ?? 255;
            const minimumKey = key.replace('Function', 'MinBrightness');
            const cycleKey = key.replace('Function', 'CycleTimeMs');
            const minimum = Math.min(formData[minimumKey] ?? 0, brightness);
            const animated = [1, 2, 5, 6].includes(Number(formData[key]));
            const name = field.label;
            return (
              <div key={key}>
                {renderField([key, field])}
                <Field label={t`${name}, maximum brightness`}>
                  {id => (
                    <Range
                      id={id}
                      min={0}
                      max={255}
                      value={brightness}
                      figure={pct(brightness)}
                      unit='%'
                      disabled={
                        Number(formData[key]) === 0 || isProfileFieldLocked(formData, brightnessKey)
                      }
                      onInput={value =>
                        setFields({
                          [brightnessKey]: value,
                          [minimumKey]: Math.min(minimum, value),
                        })
                      }
                    />
                  )}
                </Field>
                {animated && (
                  <>
                    <Field label={t`${name}, minimum brightness`}>
                      {id => (
                        <Range
                          id={id}
                          min={0}
                          max={255}
                          value={minimum}
                          figure={pct(minimum)}
                          unit='%'
                          disabled={isProfileFieldLocked(formData, minimumKey)}
                          onInput={value =>
                            setFields({ [minimumKey]: Math.min(value, brightness) })
                          }
                        />
                      )}
                    </Field>
                    <Field label={t`${name}, cycle time`}>
                      {id => (
                        <DraftInput
                          id={id}
                          type='number'
                          inputMode='decimal'
                          unit='s'
                          width={140}
                          min={0.5}
                          max={10}
                          step={0.1}
                          value={(formData[cycleKey] ?? 3000) / 1000}
                          disabled={isProfileFieldLocked(formData, cycleKey)}
                          onCommit={text =>
                            setFields({ [cycleKey]: Math.round(Number(text) * 1000) })
                          }
                        />
                      )}
                    </Field>
                  </>
                )}
              </div>
            );
          })}
          {defaults.map(renderField)}
          {advanced.length > 0 && (
            <details className='group mt-2'>
              <summary className='am-link cursor-pointer list-none [&::-webkit-details-marker]:hidden'>
                <span className='group-open:hidden'>{t`Show advanced hardware settings`}</span>
                <span className='hidden group-open:inline'>
                  {t`Hide advanced hardware settings`}
                </span>
              </summary>
              <div className='mt-2'>{advanced.map(renderField)}</div>
            </details>
          )}
        </>
      )}
    </div>
  );
}
