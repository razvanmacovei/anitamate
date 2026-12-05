import { useEffect, useState } from 'preact/hooks';
import { Trans, useLingui } from '@lingui/react/macro';
import {
  currentProfileValues,
  machineBoardName,
  parseProfileSelection,
  profileToForm,
  profileProblems,
  confirmProfileApply,
  waitForMachineHardware,
  PROFILE_FIELDS,
} from '../../utils/machineProfiles.js';
import { getCachedSettings, updateSettingsCache } from '../../services/ApiService.js';
import { requestSettings } from '../../utils/settingsRequest.js';
import { Field } from '../../ui/Field.jsx';
import { Pill, TextLink } from '../../ui/Controls.jsx';
import { Glyph } from '../../ui/Glyph.jsx';
import { Caption, Links, Note } from '../../ui/settings/parts.jsx';
import { MachineProfileControl } from '../../ui/settings/MachineProfileControl.jsx';
import { splitPidString } from '../Settings/settingsForm.js';
import { InfoNote } from './InfoNote.jsx';
import { postSettings } from './setupState.js';

export function MachineStep({ onSaved, onDirty, onConfigure }) {
  const { t } = useLingui();
  const [formData, setFormData] = useState(() => {
    const settings = getCachedSettings() || {};
    return { ...settings, ...splitPidString(settings.pid) };
  });
  const [loading, setLoading] = useState(true);
  const [loadError, setLoadError] = useState('');
  useEffect(() => {
    let cancelled = false;
    let timer;
    const refresh = async () => {
      try {
        const settings = await requestSettings({}, 5000);
        if (cancelled) return;
        updateSettingsCache(settings);
        setFormData({ ...settings, ...splitPidString(settings.pid) });
        setLoadError('');
        if (settings.machineProfileBoard) {
          setLoading(false);
          return;
        }
      } catch (err) {
        if (cancelled) return;
        setLoadError(err.message);
      }
      timer = setTimeout(refresh, 1000);
    };
    refresh();
    return () => {
      cancelled = true;
      clearTimeout(timer);
    };
  }, []);
  const [saving, setSaving] = useState(false);
  const [applied, setApplied] = useState(false);
  const [confirmation, setConfirmation] = useState(null);
  const [error, setError] = useState('');
  const setFields = values => {
    setFormData(previous => ({ ...previous, ...values }));
    setApplied(false);
    setConfirmation(null);
    onDirty?.();
  };
  const caps = formData.machineProfileCapabilities || {};
  const detectedCapabilities = [
    { label: caps.dualBoiler ? t`Dual boiler` : t`Single boiler`, available: true },
    { label: t`Pressure control`, available: caps.pressure },
    { label: t`Hardware scales`, available: caps.hardwareScale },
    { label: t`Gear pump add-on`, available: caps.gearpumpAddon },
    { label: t`Alba add-on`, available: caps.albaAddon },
  ];
  const [resolvedProfile, setResolvedProfile] = useState(null);
  const selection = parseProfileSelection(formData.machineProfileSelection);
  const profile = selection?.settings
    ? selection
    : resolvedProfile?.id === selection?.id
      ? resolvedProfile
      : null;
  const problems = profile ? profileProblems(profile, formData) : [];
  const apply = async (confirmed = false) => {
    if (loading || !profile || saving || problems.length) return;
    setSaving(true);
    setError('');
    try {
      const appliedData = selection?.settings
        ? formData
        : { ...formData, ...profileToForm(profile) };
      const accepted = await confirmProfileApply(appliedData, changed => {
        if (confirmed && JSON.stringify(changed) === JSON.stringify(confirmation)) return true;
        setConfirmation(changed);
        return false;
      });
      if (!accepted) return;
      setConfirmation(null);
      const values = currentProfileValues(
        appliedData,
        formData.machineProfileCapabilities || {},
        !!formData.machineHardwareConfiguration,
      );
      await postSettings({
        ...values,
        machineProfileSelection: appliedData.machineProfileSelection || '',
      });
      setFormData(appliedData);
      updateSettingsCache(await waitForMachineHardware());
      setApplied(true);
      onSaved?.(profile);
    } catch (err) {
      setError(err.message);
    } finally {
      setSaving(false);
    }
  };
  return (
    <div>
      <Note>
        <Trans>Pick your machine to apply its recommended settings.</Trans>
      </Note>
      <MachineProfileControl
        formData={formData}
        setFields={setFields}
        onProfileResolved={setResolvedProfile}
        wizard
        disabled={saving || loading}
      />
      <Links className='py-2'>
        <TextLink disabled={saving} onClick={onConfigure}>
          {t`Machine not listed? Continue and configure it later`}
        </TextLink>
      </Links>
      {loading && (
        <Caption role='status' className='py-2 font-medium'>
          {t`Waiting for the controller to report its configuration`}
        </Caption>
      )}
      {loadError && <InfoNote tone='error' title={loadError} />}
      {error && (
        <InfoNote tone='error' title={t`Saving failed`}>
          {error}
        </InfoNote>
      )}
      {applied && <InfoNote tone='success' title={t`Machine settings saved`} />}
      {confirmation && (
        <InfoNote tone='warning' title={t`Replace these machine settings?`}>
          <ul className='m-0 mt-1 list-none p-0'>
            {confirmation.map(([key, value]) => (
              <li key={key}>
                {PROFILE_FIELDS[key].label}: <span className='text-ink'>{String(value)}</span>
              </li>
            ))}
          </ul>
          <Links className='mt-4'>
            <TextLink tone='ink' disabled={saving} onClick={() => apply(true)}>
              {t`Replace them`}
            </TextLink>
            <TextLink disabled={saving} onClick={() => setConfirmation(null)}>
              {t`Cancel`}
            </TextLink>
          </Links>
        </InfoNote>
      )}
      {!applied && (
        <div className='flex flex-wrap items-center gap-x-6 gap-y-3 pt-4'>
          <Pill
            disabled={loading || saving || !!confirmation || !profile || problems.length > 0}
            onClick={() => apply()}
          >
            {saving ? t`Applying` : t`Apply the preset`}
          </Pill>
          {saving && (
            <Caption role='status' className='font-medium'>
              {t`Waiting for the controller to confirm`}
            </Caption>
          )}
        </div>
      )}
      {!loading && formData.machineProfileBoard && (
        <div className='mt-10'>
          <Field label={t`Detected board`}>
            <span className='text-body text-ink text-right'>
              {machineBoardName(formData.machineProfileBoard, caps)}
            </span>
          </Field>
          <ul className='m-0 grid list-none grid-cols-1 gap-x-6 gap-y-2 p-0 sm:grid-cols-2'>
            {detectedCapabilities.map(({ label, available }) => (
              <li
                key={label}
                className={`text-label flex items-center gap-2 ${available ? 'text-ink' : 'text-roast'}`}
              >
                <Glyph
                  name={available ? 'check' : 'minus'}
                  size={18}
                  className={available ? 'text-ink' : 'text-grad'}
                />
                <span>{label}</span>
                <span className='sr-only'>{available ? t`Available` : t`Not detected`}</span>
              </li>
            ))}
          </ul>
        </div>
      )}
    </div>
  );
}
