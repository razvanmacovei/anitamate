import { useCallback, useEffect, useMemo, useRef, useState } from 'preact/hooks';
import { useLocation, useRoute } from 'preact-iso';
import lazy from 'preact-iso/lazy';
import { Plural, Trans, useLingui } from '@lingui/react/macro';
import { t } from '@lingui/core/macro';
import { confirmProfileApply, waitForMachineHardware } from '../../utils/machineProfiles.js';
import { requestSettings } from '../../utils/settingsRequest.js';
import {
  machine,
  prefetchSettings,
  updateSettingsCache,
  getCachedSettings,
} from '../../services/ApiService.js';
import {
  getDashboardLayout,
  setDashboardLayout,
  setClock24h,
} from '../../utils/dashboardManager.js';
import { downloadJson } from '../../utils/download.js';
import { validateTankCalibration } from '../../utils/waterLevel.js';
import { useProfileList } from '../../services/hooks.js';
import { isApp } from '../../app/platform.js';
import { Capsule, TextLink } from '../../ui/Controls.jsx';
import { PageTitle } from '../../ui/PageTitle.jsx';
import { ErrorState, InlineNotice, Loading } from '../../ui/States.jsx';
import { Caption, Links, SectionStack } from '../../ui/settings/parts.jsx';
import { SettingsTabs } from '../../ui/settings/SettingsNav.jsx';
import {
  BOOT_PLUGIN_KEYS,
  CHECKBOX_KEYS,
  parseAutoWakeupSchedules,
  serializeAutoWakeupSchedules,
  splitPidString,
} from './settingsForm.js';
import { GeneralTab } from './tabs/GeneralTab.jsx';

const LazyMachineTab = lazy(() => import('./tabs/MachineTab.jsx').then(m => m.MachineTab));
const LazyCalibrationTab = lazy(() =>
  import('./tabs/CalibrationTab.jsx').then(m => m.CalibrationTab),
);
const LazyPluginsTab = lazy(() => import('./tabs/PluginsTab.jsx').then(m => m.PluginsTab));
const LazyBluetoothTab = lazy(() => import('./tabs/BluetoothTab.jsx').then(m => m.BluetoothTab));
const LazyScaleSourceSection = lazy(() =>
  import('./tabs/BluetoothTab.jsx').then(m => m.ScaleSourceSection),
);
const LazySystemTab = lazy(() => import('./tabs/SystemTab.jsx').then(m => m.SystemTab));

// Device facts GET /api/settings reports for display only; never saved, exported or imported.
const READ_ONLY_KEYS = [
  'deviceIp',
  'setupDone',
  'apMode',
  'setupStep',
  'machineHardwareApplyPending',
  'machineHardwareReady',
  'machineHardwareError',
  'steamControlsAvailable',
  'machineProfileBoard',
  'machineProfileCapabilities',
  'machineHardwareConfiguration',
  'machineProfileSupportedFields',
];

// Form-only fields that never come back from GET /api/settings.
const FORM_ONLY_KEYS = [
  'kf',
  'button0',
  'button1',
  'button2',
  'standbyDisplayEnabled',
  'dashboardLayout',
];

// Owned by the Bluetooth pairing flow; only a settings import may write them (GM-288).
const IMPORT_ONLY_KEYS = ['savedScale', 'savedScaleName'];

// Changes the firmware only picks up after a restart: Wi-Fi, time zone and the boot-time plugins.
const RESTART_KEYS = [
  'wifiSsid',
  'wifiPassword',
  'apPassword',
  'mdnsName',
  'timezone',
  ...BOOT_PLUGIN_KEYS,
  'haIP',
  'haPort',
  'haUser',
  'haPassword',
  'haTopic',
  'smartGrindIp',
  'smartGrindMode',
];

const DEFAULT_SCALE_FACTOR_1 = -2500.0;
const DEFAULT_SCALE_FACTOR_2 = 2500.0;
const DEFAULT_HARDWARE_SCALE_SAMPLE_RATE_SPS = 10;
const DEFAULT_HARDWARE_SCALE_FILTER_ALPHA = 0.8;
const DEFAULT_SCHEDULES = [{ time: '07:00', days: [true, true, true, true, true, true, true] }];

function splitButtons(buttonBehavior) {
  if (!buttonBehavior) return {};
  const [button0, button1, button2] = buttonBehavior.split(',');
  return { button0, button1, button2 };
}

function transformFetchedSettings(fetchedSettings) {
  if (!fetchedSettings) return {};
  const buttonFields = fetchedSettings.buttonBehavior
    ? splitButtons(fetchedSettings.buttonBehavior)
    : {};
  const settingsWithToggle = {
    ...fetchedSettings,
    ...buttonFields,
    standbyDisplayEnabled:
      fetchedSettings.standbyDisplayEnabled !== undefined
        ? fetchedSettings.standbyDisplayEnabled
        : fetchedSettings.standbyBrightness > 0,
    // Older firmware does not report it; the screen is then upright.
    displayRotated: !!fetchedSettings.displayRotated,
    // Stored locally, never returned by the machine.
    dashboardLayout: getDashboardLayout(),
  };

  const sf1 = Number(fetchedSettings.scaleFactor1);
  const sf2 = Number(fetchedSettings.scaleFactor2);
  settingsWithToggle.scaleFactor1 =
    Number.isFinite(sf1) && Math.abs(sf1) > 0.001 ? sf1 : DEFAULT_SCALE_FACTOR_1;
  settingsWithToggle.scaleFactor2 =
    Number.isFinite(sf2) && Math.abs(sf2) > 0.001 ? sf2 : DEFAULT_SCALE_FACTOR_2;
  const sampleRate = Number(fetchedSettings.hardwareScaleSampleRateSps);
  settingsWithToggle.hardwareScaleSampleRateSps =
    sampleRate === 80 ? 80 : DEFAULT_HARDWARE_SCALE_SAMPLE_RATE_SPS;
  const idleAlpha = Number(fetchedSettings.hardwareScaleIdleAlpha);
  settingsWithToggle.hardwareScaleIdleAlpha =
    Number.isFinite(idleAlpha) && idleAlpha > 0 && idleAlpha <= 1
      ? idleAlpha
      : DEFAULT_HARDWARE_SCALE_FILTER_ALPHA;
  const activeAlpha = Number(fetchedSettings.hardwareScaleActiveAlpha);
  settingsWithToggle.hardwareScaleActiveAlpha =
    Number.isFinite(activeAlpha) && activeAlpha > 0 && activeAlpha <= 1
      ? activeAlpha
      : DEFAULT_HARDWARE_SCALE_FILTER_ALPHA;

  if (fetchedSettings.pid) {
    const split = splitPidString(fetchedSettings.pid);
    settingsWithToggle.pid = split.pid;
    settingsWithToggle.kf = split.kf;
  }
  return settingsWithToggle;
}

function isTruthySetting(value) {
  return value === true || value === 1 || value === '1' || value === 'true' || value === 'on';
}

// Maps a full or partial settings file onto form fields; keys the file lacks stay untouched.
function normalizeImportedSettings(data, knownKeys) {
  if (!data || typeof data !== 'object' || Array.isArray(data)) {
    throw new Error(t`The file does not contain a settings object.`);
  }
  const fields = {};
  const ignored = [];
  for (const [key, value] of Object.entries(data)) {
    if (!knownKeys.has(key) || value === null || typeof value === 'object') {
      ignored.push(key);
    } else {
      fields[key] = CHECKBOX_KEYS.includes(key) ? isTruthySetting(value) : value;
    }
  }
  const count = Object.keys(fields).length;
  // API-shaped files carry "p,i,d,kf" and "b0,b1,b2"; the form edits those as separate fields.
  if (typeof fields.pid === 'string' && fields.pid.split(',').length >= 4) {
    Object.assign(fields, splitPidString(fields.pid));
  }
  if (fields.buttonBehavior && fields.button0 === undefined) {
    Object.assign(fields, splitButtons(String(fields.buttonBehavior)));
  }
  if (fields.standbyBrightness !== undefined && fields.standbyDisplayEnabled === undefined) {
    fields.standbyDisplayEnabled = Number(fields.standbyBrightness) > 0;
  }
  const schedules =
    fields.autowakeupSchedules !== undefined
      ? parseAutoWakeupSchedules(fields.autowakeupSchedules)
      : null;
  return { fields, schedules, ignored, count };
}

function buildSubmitFormData(formData, autowakeupSchedules, restart, importedKeys) {
  const formDataToSubmit = new FormData();

  for (const [key, value] of Object.entries(formData)) {
    if (value === undefined || value === null || READ_ONLY_KEYS.includes(key)) continue;
    if (IMPORT_ONLY_KEYS.includes(key) && !importedKeys.has(key)) continue;

    if (CHECKBOX_KEYS.includes(key)) {
      // Always explicit: the firmware leaves absent booleans untouched (GM-214).
      formDataToSubmit.set(key, value ? '1' : '0');
    } else {
      formDataToSubmit.set(key, String(value));
    }
  }

  formDataToSubmit.set('steamPumpPercentage', String(formData.steamPumpPercentage ?? 0));
  formDataToSubmit.set(
    'altRelayFunction',
    formData.altRelayFunction !== undefined ? String(formData.altRelayFunction) : '1',
  );
  formDataToSubmit.set(
    'buttonBehavior',
    `${formData.button0},${formData.button1},${formData.button2}`,
  );

  if (formData.pid && formData.kf !== undefined) {
    const combinedPid = `${formData.pid},${formData.kf}`;
    formDataToSubmit.set('pid', combinedPid);
  }

  formDataToSubmit.set('autowakeupSchedules', serializeAutoWakeupSchedules(autowakeupSchedules));

  if (!formData.standbyDisplayEnabled) {
    formDataToSubmit.set('standbyBrightness', '0');
  }

  if (restart) {
    formDataToSubmit.append('restart', '1');
  }

  return formDataToSubmit;
}

// Values compare as text: an edited number input yields "16" where the machine sent 16.
const sameValue = (a, b) => String(a ?? '') === String(b ?? '');

function changedKeys(form, base) {
  const keys = new Set([...Object.keys(form), ...Object.keys(base)]);
  return [...keys].filter(key => !READ_ONLY_KEYS.includes(key) && !sameValue(form[key], base[key]));
}

const FORM_TABS = ['general', 'machine', 'plugins', 'bluetooth'];

/**
 * The save band (plan 7.5): an opaque ground band fixed to the bottom of the viewport (above the
 * section band on phones) with a hairline on top, shown only while the form has unsaved edits or
 * just saved. One solid Capsule centred, the other choices as latte words; "Save and restart"
 * takes the Capsule when a change needs a restart, and the honey line says why.
 */
function SaveFooter({
  formId,
  dirty,
  restartNeeded,
  submitting,
  justSaved,
  error,
  onRequest,
  onDiscard,
}) {
  const { t } = useLingui();
  if (!dirty && !justSaved && !error) return null;
  return (
    <>
      {/* Keeps the last rows reachable above the band. */}
      <div aria-hidden='true' className='h-32' />
      <div className='am-band fixed inset-x-0 bottom-[calc(var(--am-bottom-nav)+env(safe-area-inset-bottom))] z-40 transition-[opacity,translate] duration-(--am-dur-modal-in) ease-out sm:bottom-0 sm:pb-[env(safe-area-inset-bottom)] starting:translate-y-2 starting:opacity-0 motion-reduce:starting:translate-y-0'>
        <div className='px-gutter mx-auto flex max-w-[640px] flex-col items-center gap-2 py-4 text-center'>
          {dirty ? (
            <>
              <Links>
                <Capsule type='submit' form={formId} disabled={submitting}>
                  {submitting ? t`Saving` : restartNeeded ? t`Save and restart` : t`Save changes`}
                </Capsule>
                <TextLink disabled={submitting} onClick={() => onRequest(!restartNeeded)}>
                  {restartNeeded ? t`Save without restarting` : t`Save and restart`}
                </TextLink>
                <TextLink disabled={submitting} onClick={onDiscard}>
                  {t`Discard`}
                </TextLink>
              </Links>
              {restartNeeded && (
                <Caption className='text-honey'>
                  {t`Wi-Fi, time zone and plugin changes apply after a restart.`}
                </Caption>
              )}
            </>
          ) : (
            justSaved && (
              <Caption role='status' className='py-3'>
                {t`Saved`}
              </Caption>
            )
          )}
          {error && (
            <InlineNotice tone='error'>{t`The settings could not be saved: ${error}`}</InlineNotice>
          )}
        </div>
      </div>
    </>
  );
}

export function Settings() {
  const { t } = useLingui();
  const { params } = useRoute();
  const { route } = useLocation();
  const tab = params.tab || 'general';
  const isFormTab = FORM_TABS.includes(tab);

  const { profiles } = useProfileList();
  const [submitting, setSubmitting] = useState(false);
  const [smartDoseSaving, setSmartDoseSaving] = useState(false);
  const [formData, setFormData] = useState({});
  const [autowakeupSchedules, setAutoWakeupSchedules] = useState(DEFAULT_SCHEDULES);
  // What the machine holds, to tell unsaved edits apart.
  const [base, setBase] = useState({ data: {}, schedules: '' });
  const [saveError, setSaveError] = useState('');
  const [justSaved, setJustSaved] = useState(false);

  const [importNotice, setImportNotice] = useState(null);
  const [importedKeys, setImportedKeys] = useState(() => new Set());

  const [fetchedSettings, setFetchedSettings] = useState(() => getCachedSettings());
  const [isLoading, setIsLoading] = useState(!fetchedSettings);
  const [loadError, setLoadError] = useState(false);
  const [loadAttempt, setLoadAttempt] = useState(0);

  useEffect(() => {
    if (!fetchedSettings) {
      setLoadError(false);
      prefetchSettings()
        .then(data => {
          setFetchedSettings(data);
          setIsLoading(false);
        })
        .catch(err => {
          console.error('Failed to prefetch settings:', err);
          setLoadError(true);
          setIsLoading(false);
        });
    }
  }, [fetchedSettings, loadAttempt]);

  const formRef = useRef();
  const importInput = useRef();
  // "Save and restart" / "Save without restarting" choose the restart flag for the next submit.
  const restartChoice = useRef(null);

  useEffect(() => {
    if (fetchedSettings) {
      const settingsWithToggle = transformFetchedSettings(fetchedSettings);
      const parsedSchedules = parseAutoWakeupSchedules(fetchedSettings.autowakeupSchedules);
      setAutoWakeupSchedules(parsedSchedules);
      setClock24h(!!fetchedSettings.clock24hFormat);
      setFormData(settingsWithToggle);
      setBase({
        data: settingsWithToggle,
        schedules: serializeAutoWakeupSchedules(parsedSchedules),
      });
    } else {
      setFormData({});
      setAutoWakeupSchedules(DEFAULT_SCHEDULES);
    }
  }, [fetchedSettings]);

  useEffect(() => {
    if (!justSaved) return undefined;
    const timer = setTimeout(() => setJustSaved(false), 2500);
    return () => clearTimeout(timer);
  }, [justSaved]);

  // One field, with the side effects the old form had (local clock and layout, standby display).
  const set = useCallback((key, value) => {
    if (key === 'clock24hFormat') setClock24h(value);
    if (key === 'dashboardLayout') {
      // Stored in this browser right away; nothing to save on the machine.
      setDashboardLayout(value);
      setBase(prev => ({ ...prev, data: { ...prev.data, dashboardLayout: value } }));
    }
    setFormData(prev => {
      const next = { ...prev, [key]: value };
      if (key === 'standbyDisplayEnabled' && !value) next.standbyBrightness = 0;
      return next;
    });
  }, []);

  const setFields = useCallback(values => {
    setFormData(prev => ({ ...prev, ...values }));
  }, []);

  // A value the machine already stored by itself (autosave, calibration, cleaning).
  const commit = useCallback((key, value) => {
    setFormData(prev => ({ ...prev, [key]: value }));
    setBase(prev => ({ ...prev, data: { ...prev.data, [key]: value } }));
  }, []);

  const onSmartDoseSaved = useCallback(
    (key, value, settings) => {
      updateSettingsCache(settings);
      commit(key, value);
    },
    [commit],
  );

  const changed = useMemo(() => changedKeys(formData, base.data), [formData, base.data]);
  const schedulesChanged = serializeAutoWakeupSchedules(autowakeupSchedules) !== base.schedules;
  const dirty = !isLoading && (changed.length > 0 || schedulesChanged);
  const restartNeeded = changed.some(key => RESTART_KEYS.includes(key));

  const onSubmit = useCallback(
    async (e, restart = false) => {
      if (e) e.preventDefault();
      // Imports skip native validation, and the tank fields are only mounted on the Machine tab.
      const tankErrors = validateTankCalibration(
        formData.emptyTankDistance,
        formData.fullTankDistance,
      );
      if (
        !isLoading &&
        machine.value.capabilities.ledControl &&
        (tankErrors.empty || tankErrors.full)
      ) {
        if (tab === 'machine') formRef.current.reportValidity();
        else route('/settings/machine');
        return;
      }
      if (smartDoseSaving || submitting) return;
      setSubmitting(true);
      setSaveError('');
      const formDataToSubmit = buildSubmitFormData(
        formData,
        autowakeupSchedules,
        restart,
        importedKeys,
      );

      try {
        if (!(await confirmProfileApply(formData))) return;
        let data = await requestSettings({
          method: 'POST',
          body: formDataToSubmit,
        });
        if (!restart && data.machineHardwareApplyPending) data = await waitForMachineHardware();

        const splitPid = data.pid ? splitPidString(data.pid) : null;
        const buttonFields = data.buttonBehavior ? splitButtons(data.buttonBehavior) : {};

        const updatedData = {
          ...data,
          ...(splitPid !== null ? { pid: splitPid.pid, kf: splitPid.kf } : {}),
          ...buttonFields,
          standbyDisplayEnabled:
            data.standbyBrightness > 0 ? formData.standbyDisplayEnabled : false,
          displayRotated: !!data.displayRotated,
          dashboardLayout: getDashboardLayout(),
        };

        updateSettingsCache(data);
        setFormData(updatedData);
        setBase({
          data: updatedData,
          schedules: serializeAutoWakeupSchedules(autowakeupSchedules),
        });
        setImportNotice(null);
        setImportedKeys(new Set());
        setJustSaved(true);
      } catch (error) {
        console.error('Failed to save settings:', error);
        setSaveError(error.message);
      } finally {
        setSubmitting(false);
      }
    },
    [
      formData,
      autowakeupSchedules,
      importedKeys,
      tab,
      route,
      isLoading,
      smartDoseSaving,
      submitting,
    ],
  );

  const onFormSubmit = e => {
    const restart = restartChoice.current ?? restartNeeded;
    restartChoice.current = null;
    onSubmit(e, restart);
  };

  // Submit through the form so native validation runs, with an explicit restart choice.
  const requestSave = restart => {
    restartChoice.current = restart;
    formRef.current?.requestSubmit();
    restartChoice.current = null;
  };

  const onExport = useCallback(() => {
    const autowakeupSchedulesStr = serializeAutoWakeupSchedules(autowakeupSchedules);
    const exported = { ...formData, autowakeupSchedules: autowakeupSchedulesStr };
    READ_ONLY_KEYS.forEach(key => delete exported[key]);
    downloadJson(exported, 'settings.json');
  }, [formData, autowakeupSchedules]);

  const onUpload = async evt => {
    const input = evt.target;
    const file = input.files?.[0];
    if (!file) return;
    try {
      // Merging onto a form that never loaded would save defaults over the real settings.
      if (isLoading || !Object.keys(formData).length) {
        throw new Error(t`Settings have not loaded yet.`);
      }
      const knownKeys = new Set([...Object.keys(formData), ...FORM_ONLY_KEYS]);
      READ_ONLY_KEYS.forEach(key => knownKeys.delete(key));
      const { fields, schedules, ignored, count } = normalizeImportedSettings(
        JSON.parse(await file.text()),
        knownKeys,
      );
      if (!count) throw new Error(t`The file contains no known settings.`);

      setFormData(prev => ({ ...prev, ...fields }));
      setImportedKeys(prev => new Set([...prev, ...Object.keys(fields)]));
      if (schedules) setAutoWakeupSchedules(schedules);
      if (fields.clock24hFormat !== undefined) setClock24h(fields.clock24hFormat);
      if (fields.dashboardLayout !== undefined) setDashboardLayout(fields.dashboardLayout);
      setImportNotice({ error: false, name: file.name, count, ignored });
    } catch (error) {
      setImportNotice({ error: true, name: file.name, message: error.message });
    } finally {
      // Lets the same file be picked again.
      input.value = '';
    }
  };

  const onDiscard = useCallback(() => {
    const current = getCachedSettings() ?? fetchedSettings;
    const data = transformFetchedSettings(current);
    const schedules = parseAutoWakeupSchedules(current?.autowakeupSchedules);
    setFormData(data);
    setAutoWakeupSchedules(schedules);
    setBase({ data, schedules: serializeAutoWakeupSchedules(schedules) });
    setClock24h(!!current?.clock24hFormat);
    setDashboardLayout(data.dashboardLayout);
    setImportNotice(null);
    setImportedKeys(new Set());
    setSaveError('');
  }, [fetchedSettings]);

  const settingsTabs = [
    { value: 'general', label: t`General` },
    { value: 'machine', label: t({ message: 'Machine', context: 'settings tab' }) },
    { value: 'calibration', label: t`Calibration` },
    { value: 'bluetooth', label: t`Scales` },
    { value: 'plugins', label: t`Plugins` },
    { value: 'system', label: t`System` },
  ].map(item => ({ ...item, href: `/settings/${item.value}` }));
  const tabLabel = settingsTabs.find(item => item.value === tab)?.label ?? t`Settings`;
  const pageTitle = isApp ? t`Device settings` : t`Settings`;

  const importName = importNotice?.name;
  const importMessage = importNotice?.message;
  const importCount = importNotice?.count ?? 0;
  const ignoredEntries = importNotice?.ignored?.join(', ');

  const formProps = { form: formData, set, setFields, commit, profiles };

  return (
    <div className='st-body min-w-0'>
      <PageTitle
        title={`${pageTitle}, ${tabLabel}`}
        below={<SettingsTabs items={settingsTabs} value={tab} ariaLabel={pageTitle} />}
        className='-mt-2'
      />

      <div className='desk:mt-14 mt-10'>
        {importNotice && (
          <div className='mb-12 flex flex-col items-center gap-3 text-center'>
            {importNotice.error ? (
              <InlineNotice tone='error'>
                <Trans>
                  Could not import {importName}: {importMessage}
                </Trans>
              </InlineNotice>
            ) : (
              <InlineNotice tone='info'>
                <Trans>
                  Loaded <Plural value={importCount} one='# setting' other='# settings' /> from{' '}
                  {importName}. All other settings are kept. Save to apply.
                </Trans>
                {importNotice.ignored.length > 0 && (
                  <span className='text-latte mt-1 block'>
                    <Trans>Ignored unknown entries: {ignoredEntries}</Trans>
                  </span>
                )}
              </InlineNotice>
            )}
            <TextLink onClick={importNotice.error ? () => setImportNotice(null) : onDiscard}>
              {importNotice.error ? t`Dismiss` : t`Discard the import`}
            </TextLink>
          </div>
        )}

        {loadError && !fetchedSettings ? (
          <ErrorState
            title={t`The settings could not be loaded`}
            action={
              <TextLink
                onClick={() => {
                  setIsLoading(true);
                  setLoadAttempt(n => n + 1);
                }}
              >
                {t`Try again`}
              </TextLink>
            }
          >
            <Trans>Check that the machine is on and on the same network.</Trans>
          </ErrorState>
        ) : (
          <>
            <form
              id='settings-page-form'
              key='settings'
              ref={formRef}
              method='post'
              action='/api/settings'
              onSubmit={onFormSubmit}
              className={isFormTab ? '' : 'hidden'}
            >
              {isFormTab && isLoading && <Loading />}
              {tab === 'general' && !isLoading && <GeneralTab {...formProps} />}
              {tab === 'machine' && !isLoading && <LazyMachineTab {...formProps} />}
              {tab === 'plugins' && !isLoading && (
                <LazyPluginsTab
                  {...formProps}
                  schedules={autowakeupSchedules}
                  setSchedules={setAutoWakeupSchedules}
                  onSmartDoseSaved={onSmartDoseSaved}
                  onSmartDoseSaving={setSmartDoseSaving}
                  settingsDisabled={submitting}
                />
              )}
              {tab === 'bluetooth' && (
                <SectionStack>
                  <LazyBluetoothTab />
                  {!isLoading && machine.value.capabilities.hardwareScale && (
                    <LazyScaleSourceSection {...formProps} />
                  )}
                </SectionStack>
              )}
            </form>

            {tab === 'calibration' && <LazyCalibrationTab {...formProps} />}
            {tab === 'system' && (
              <LazySystemTab onExport={onExport} onImport={() => importInput.current?.click()} />
            )}
          </>
        )}
      </div>

      <input
        ref={importInput}
        onChange={onUpload}
        className='hidden'
        type='file'
        accept='.json,application/json'
      />

      <SaveFooter
        formId='settings-page-form'
        dirty={dirty}
        restartNeeded={restartNeeded}
        submitting={submitting || smartDoseSaving}
        justSaved={justSaved}
        error={saveError}
        onRequest={requestSave}
        onDiscard={onDiscard}
      />
    </div>
  );
}
