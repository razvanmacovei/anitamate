import { useContext, useState } from 'preact/hooks';
import { useLingui } from '@lingui/react/macro';
import { saveSmartDoseSetting, smartDoseModes } from '../../utils/smartDoseSettings.js';
import { ApiServiceContext, machine, getCachedSettings } from '../../services/ApiService.js';
import { Field, Toggle } from '../../ui/Field.jsx';
import { Choice } from '../../ui/Tabs.jsx';
import { TextLink } from '../../ui/Controls.jsx';
import { Numeral } from '../../ui/Numeral.jsx';
import { InlineNotice } from '../../ui/States.jsx';
import { Caption, Links, Note, Section } from '../../ui/settings/parts.jsx';

const EXPANSION_KEY = 'smartDoseAccessoryExpansion';
function initialExpansion() {
  try {
    return {
      cup: true,
      portafilter: true,
      ...JSON.parse(localStorage.getItem(EXPANSION_KEY) || '{}'),
    };
  } catch {
    return { cup: true, portafilter: true };
  }
}

/**
 * Smart dosing (plugin section). Every control here saves on its own through
 * saveSmartDoseSetting, as before; other settings edits stay drafts until "Save changes".
 */
export default function SmartDoseSettings({ formData, onSaved, onSaving, disabled = false }) {
  const { t } = useLingui();
  const api = useContext(ApiServiceContext);
  const [message, setMessage] = useState('');
  const [busy, setBusy] = useState(false);
  const [calibrating, setCalibrating] = useState(null);
  const [feedback, setFeedback] = useState({});
  const [expanded, setExpanded] = useState(initialExpansion);
  const hardwareSupported = !!machine.value.capabilities.hardwareScale;
  const modes = smartDoseModes(formData, hardwareSupported);
  const changeExpansion = (accessory, value) => {
    setExpanded(previous => {
      const next = { ...previous, [accessory]: value };
      try {
        localStorage.setItem(EXPANSION_KEY, JSON.stringify(next));
      } catch {
        /* Storage may be unavailable. */
      }
      return next;
    });
  };
  const saveValue = async (key, value) => {
    setBusy(true);
    onSaving(true);
    try {
      const settings = await saveSmartDoseSetting(key, value);
      onSaved(key, settings[key], settings);
      if (key === 'dosingCupEnabled' || key === 'portafilterEnabled')
        changeExpansion(key === 'dosingCupEnabled' ? 'cup' : 'portafilter', value);
      setMessage(key === 'smartDoseActive' ? t`Saved. Restart to apply.` : t`Saved`);
    } catch {
      setMessage(t`Could not save. Check the connection and try again.`);
    } finally {
      setBusy(false);
      onSaving(false);
    }
  };
  const calibrate = async accessory => {
    setBusy(true);
    setCalibrating(accessory);
    onSaving(true);
    setFeedback(previous => ({ ...previous, [accessory]: null }));
    try {
      const res = await api.request({ tp: 'req:smart-dose:calibrate', accessory });
      if (!res.ok)
        throw new Error(
          t`Use brew mode while idle, with Automagic off, and wait for a steady weight above zero on the selected scale.`,
        );
      const key = accessory === 'cup' ? 'dosingCupWeight' : 'portafilterWeight';
      // The response already contains the persisted calibration. Reflect it
      // immediately; a subsequent settings refresh is not required to show success.
      const value = accessory === 'cup' ? res.smartDose.cupWeight : res.smartDose.portafilterWeight;
      onSaved(key, value, { ...(getCachedSettings() || {}), [key]: value });
      const grams = value.toFixed(1);
      setFeedback(previous => ({
        ...previous,
        [accessory]: { ok: true, text: t`Weight saved, ${grams} g` },
      }));
    } catch (error) {
      setFeedback(previous => ({
        ...previous,
        [accessory]: {
          ok: false,
          text: error.message || t`Could not save the weight. Check the connection and try again.`,
        },
      }));
    } finally {
      setBusy(false);
      setCalibrating(null);
      onSaving(false);
    }
  };

  const scaleChoices = [
    { value: 'bluetooth', label: t`Bluetooth` },
    { value: 'hardware', label: t`Built-in` },
  ];
  const locked = busy || disabled;

  return (
    <Section
      title={t`Smart dosing`}
      toggle={{
        checked: !!formData.smartDoseActive,
        onChange: value => saveValue('smartDoseActive', value),
        disabled: locked,
        ariaLabel: t`Smart dosing`,
      }}
      help={t`Measures and records the coffee dose with a calibrated dosing cup or portafilter. Changes here save on their own.`}
    >
      {formData.smartDoseActive && (
        <div>
          {hardwareSupported && (
            <Field label={t`Manual dosing scale`}>
              <Choice
                ariaLabel={t`Manual dosing scale`}
                value={formData.manualDoseScale || 'bluetooth'}
                onChange={value => !locked && saveValue('manualDoseScale', value)}
                className='gap-[22px]'
                items={scaleChoices.map(c => ({ ...c, disabled: locked }))}
              />
            </Field>
          )}
          <Field
            label={t`Automagic`}
            help={t`Measures and records doses on its own with a calibrated accessory`}
          >
            {id => (
              <Toggle
                id={id}
                checked={!!formData.smartDoseAutomagic}
                disabled={locked}
                onChange={value => saveValue('smartDoseAutomagic', value)}
              />
            )}
          </Field>
          <Field
            label={t`Dose with`}
            help={
              modes.automaticAvailable
                ? t`Automatic detection is available`
                : modes.cupConfigured && modes.portafilterConfigured
                  ? t`Automatic is unavailable: on a shared scale the two accessory weights are too close to tell apart.`
                  : t`Turn on and calibrate both accessories to use Automatic.`
            }
          >
            <Choice
              ariaLabel={t`Dose with`}
              value={modes.mode === 'none' ? null : modes.mode}
              onChange={value => saveValue('smartDoseMode', value)}
              className='gap-[22px]'
              items={[
                {
                  value: 'cup',
                  label: t`Cup`,
                  disabled: locked || !modes.cupConfigured,
                },
                {
                  value: 'automatic',
                  label: t`Automatic`,
                  disabled: locked || !modes.automaticAvailable,
                },
                {
                  value: 'portafilter',
                  label: t`Portafilter`,
                  disabled: locked || !modes.portafilterConfigured,
                },
              ]}
            />
          </Field>
          {formData.smartDoseAutomagic && (
            <InlineNotice tone='warning' className='py-2'>
              {t`Turn Automagic off before calibrating, so placing an accessory on the scale does not start a dosing cycle.`}
            </InlineNotice>
          )}
          {['cup', 'portafilter'].map(accessory => {
            const cup = accessory === 'cup';
            const name = cup ? t`Dosing cup` : t`Portafilter`;
            const enabledKey = cup ? 'dosingCupEnabled' : 'portafilterEnabled';
            const scaleKey = cup ? 'smartDoseScale' : 'portafilterScale';
            const enabled = formData[enabledKey] ?? true;
            const open = enabled && expanded[accessory];
            const scale = hardwareSupported ? formData[scaleKey] || 'bluetooth' : 'bluetooth';
            const weight = Number(formData[cup ? 'dosingCupWeight' : 'portafilterWeight'] || 0);
            const result = feedback[accessory];
            const grams = weight.toFixed(1);
            const scaleName = scale === 'hardware' ? t`built-in scale` : t`Bluetooth scale`;
            const summary = !enabled
              ? t`Off`
              : weight > 0
                ? t`${grams} g on the ${scaleName}`
                : t`Not calibrated`;
            return (
              <div key={accessory} className='pt-2'>
                <Field label={name} help={summary}>
                  {id => (
                    <>
                      {enabled && (
                        <TextLink
                          aria-expanded={open ? 'true' : 'false'}
                          aria-controls={`smart-dose-${accessory}`}
                          onClick={() => changeExpansion(accessory, !open)}
                        >
                          {open ? t`Hide` : t`Calibrate`}
                        </TextLink>
                      )}
                      <Toggle
                        id={id}
                        checked={enabled}
                        disabled={locked}
                        onChange={value => saveValue(enabledKey, value)}
                      />
                    </>
                  )}
                </Field>
                {open && (
                  <div id={`smart-dose-${accessory}`} className='pb-2 pl-4'>
                    {hardwareSupported && (
                      <Field label={t`Scale`}>
                        <Choice
                          ariaLabel={t`${name} scale`}
                          value={scale}
                          onChange={value => !locked && saveValue(scaleKey, value)}
                          className='gap-[22px]'
                          items={scaleChoices.map(c => ({ ...c, disabled: locked }))}
                        />
                      </Field>
                    )}
                    <Field
                      label={t`Calibrated weight`}
                      help={
                        cup
                          ? t`Tare the empty scale, then place the empty dosing cup on it. Save a steady weight while idle in brew mode.`
                          : t`Tare the empty scale, then place the portafilter with its basket and anything that stays attached when weighing. Save a steady weight while idle in brew mode.`
                      }
                    >
                      <TextLink
                        tone='cream'
                        disabled={
                          locked || !!formData.smartDoseAutomagic || !formData.smartDoseActive
                        }
                        onClick={() => calibrate(accessory)}
                      >
                        {calibrating === accessory ? t`Saving` : t`Save the weight`}
                      </TextLink>
                      {weight > 0 ? (
                        <Numeral
                          value={weight}
                          decimals={1}
                          unit='g'
                          className='text-figure text-cream'
                        />
                      ) : (
                        <Caption>{t`Not calibrated`}</Caption>
                      )}
                    </Field>
                    {result &&
                      (result.ok ? (
                        <Note role='status' className='pb-2'>
                          {result.text}
                        </Note>
                      ) : (
                        <InlineNotice tone='error' className='pb-2'>
                          {result.text}
                        </InlineNotice>
                      ))}
                  </div>
                )}
              </div>
            );
          })}
        </div>
      )}
      {message && (
        <Links className='pt-1'>
          <Caption role='status'>{message}</Caption>
        </Links>
      )}
    </Section>
  );
}
