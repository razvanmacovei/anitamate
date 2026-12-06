import { useEffect, useRef, useState } from 'preact/hooks';
import { Trans, useLingui } from '@lingui/react/macro';
import { getCachedSettings, updateSettingsCache } from '../../services/ApiService.js';
import { requestSettings } from '../../utils/settingsRequest.js';
import { TextLink } from '../../ui/Controls.jsx';
import { InlineNotice, Loading } from '../../ui/States.jsx';
import { Links, Note } from '../../ui/settings/parts.jsx';
import { PluginCard } from '../Settings/PluginCard.jsx';
import { BOOT_PLUGIN_KEYS, parseAutoWakeupSchedules } from '../Settings/settingsForm.js';

// Everything PluginCard edits; only these are POSTed from the wizard.
export const PLUGIN_KEYS = [
  'autowakeupEnabled',
  'homekit',
  'boilerFillActive',
  'startupFillTime',
  'steamFillTime',
  'smartGrindActive',
  'smartGrindIp',
  'smartGrindMode',
  'mahlkonigActive',
  'mahlkonigRecipeProfiles',
  'homeAssistant',
  'haIP',
  'haPort',
  'haUser',
  'haPassword',
  'haTopic',
  'commutationGain',
  'convergenceGain',
  'integralGain',
  'maxPumpPower',
  'pumpSlipCoeffs',
];

// Plugins the firmware only registers at boot; changing one needs a restart.
export { BOOT_PLUGIN_KEYS };

export function usePluginForm() {
  const [formData, setFormData] = useState(() => getCachedSettings() || {});
  const [initial, setInitial] = useState(formData);
  const [schedules, updateSchedules] = useState(() =>
    parseAutoWakeupSchedules(getCachedSettings()?.autowakeupSchedules),
  );
  const [loading, setLoading] = useState(true);
  const [loadError, setLoadError] = useState('');
  const [saving, setSaving] = useState(false);
  const [reloadKey, setReloadKey] = useState(0);
  const edits = useRef({});
  const schedulesEdited = useRef(false);

  const setFields = values => {
    Object.assign(edits.current, values);
    setFormData(previous => ({ ...previous, ...values }));
  };
  const setSchedules = values => {
    schedulesEdited.current = true;
    updateSchedules(values);
  };
  const onSettingSaved = (key, value, settings) => {
    updateSettingsCache(settings);
    setFields({ [key]: value });
    setInitial(previous => ({ ...previous, [key]: value }));
  };

  useEffect(() => {
    let cancelled = false;
    setLoading(true);
    setLoadError('');
    requestSettings()
      .then(settings => {
        if (cancelled) return;
        updateSettingsCache(settings);
        setInitial(settings);
        // Keep explicit edits and preset recommendations made while the fetch was pending.
        setFormData({ ...settings, ...edits.current });
        if (!schedulesEdited.current)
          updateSchedules(parseAutoWakeupSchedules(settings.autowakeupSchedules));
      })
      .catch(error => {
        if (!cancelled) setLoadError(error.message);
      })
      .finally(() => {
        if (!cancelled) setLoading(false);
      });
    return () => {
      cancelled = true;
    };
  }, [reloadKey]);

  return {
    formData,
    setFields,
    initial,
    schedules,
    setSchedules,
    loading,
    loadError,
    saving,
    setSaving,
    onSettingSaved,
    retry: () => setReloadKey(value => value + 1),
  };
}

export function PluginsStep({ form }) {
  const { t } = useLingui();
  const { formData, setFields, schedules, setSchedules } = form;

  if (form.loading) return <Loading>{t`Loading the plugin settings`}</Loading>;
  if (form.loadError)
    return (
      <div className='flex flex-col items-center gap-3 text-center'>
        <InlineNotice tone='error'>{form.loadError}</InlineNotice>
        <Links>
          <TextLink onClick={form.retry}>{t`Try again`}</TextLink>
        </Links>
      </div>
    );
  return (
    <div>
      <Note className='mx-auto mb-10 text-center text-balance'>
        <Trans>
          AnitaMate can connect to your smart home, grinder and more. Turn on what you need now; you
          can change it any time in the settings.
        </Trans>
      </Note>
      <PluginCard
        form={formData}
        set={(key, value) => setFields({ [key]: value })}
        schedules={schedules}
        setSchedules={setSchedules}
        onSmartDoseSaved={form.onSettingSaved}
        onSmartDoseSaving={form.setSaving}
        settingsDisabled={form.saving}
      />
    </div>
  );
}
