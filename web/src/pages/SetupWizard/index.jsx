import { useState } from 'preact/hooks';
import { useLocation } from 'preact-iso';
import { Trans, useLingui } from '@lingui/react/macro';
import { getCachedSettings } from '../../services/ApiService.js';
import { useApiService, useProfileList } from '../../services/hooks.js';
import { Pill, TextLink } from '../../ui/Controls.jsx';
import { ListRow } from '../../ui/ListRow.jsx';
import { Caption, Links, Note } from '../../ui/settings/parts.jsx';
import { serializeAutoWakeupSchedules } from '../Settings/settingsForm.js';
import { InfoNote } from './InfoNote.jsx';
import { MachineStep } from './MachineStep.jsx';
import { BOOT_PLUGIN_KEYS, PLUGIN_KEYS, PluginsStep, usePluginForm } from './PluginsStep.jsx';
import { TestStep } from './TestStep.jsx';
import { WifiStep, isWifiChoiceValid } from './WifiStep.jsx';
import {
  postSettings,
  setupNeeded,
  setupSteps,
  parseSetupStep,
  savedSetupStep,
} from './setupState.js';

/**
 * The steps as a ruler (spec 5.7): a 2 px grad track with a tick per step, lit in 4 px ink up to
 * the current step, the step words under the ticks; the current word in ink with the rust index.
 */
function StepRuler({ steps, current, ariaLabel }) {
  const n = steps.length;
  const half = 50 / n;
  return (
    <ol
      aria-label={ariaLabel}
      className='relative m-0 grid list-none p-0'
      style={{ gridTemplateColumns: `repeat(${n}, minmax(0, 1fr))` }}
    >
      <span
        aria-hidden='true'
        className='bg-grad absolute top-[11px] h-[2px]'
        style={{ left: `${half}%`, right: `${half}%` }}
      />
      {current > 0 && (
        <span
          aria-hidden='true'
          className='bg-ink absolute top-[10px] h-[4px] rounded-full'
          style={{ left: `${half}%`, width: `${(current / n) * 100}%` }}
        />
      )}
      {steps.map((step, i) => (
        <li
          key={step.id}
          aria-current={i === current ? 'step' : undefined}
          className='relative flex flex-col items-center pt-[20px]'
        >
          <span
            aria-hidden='true'
            className={`absolute top-[6px] h-[12px] w-[2px] rounded-full ${i <= current ? 'bg-ink' : 'bg-scale'}`}
          />
          <span
            className={`desk:text-[16px] text-center text-[14px] leading-[1.25] font-semibold ${
              i === current ? 'text-ink' : 'text-roast'
            }`}
          >
            {step.label}
          </span>
          {i === current && (
            <span aria-hidden='true' className='bg-rust mt-2 h-[3px] w-[16px] rounded-full' />
          )}
        </li>
      ))}
    </ol>
  );
}

function FinishStep({ joinSsid, pluginsPending, configureLater }) {
  const { t } = useLingui();
  const apiService = useApiService();
  const { profiles } = useProfileList();
  const featured = profiles.filter(p => !p.utility).slice(0, 6);
  // The machine broadcasts the new selection, which moves the highlight
  const selectProfile = id => {
    apiService.request({ tp: 'req:profiles:select', id }).catch(() => {});
  };
  return (
    <div>
      {joinSsid && (
        <InfoNote title={t`AnitaMate restarts`}>
          <Trans>
            AnitaMate restarts when you finish so it can connect to {joinSsid}. Plugins you enabled
            start with it.
          </Trans>
        </InfoNote>
      )}
      {pluginsPending && (
        <InfoNote title={t`Plugins`}>
          <Trans>The plugins you enabled start the next time the machine is switched on.</Trans>
        </InfoNote>
      )}
      <Note className='mt-2'>
        {configureLater ? (
          <Trans>
            Thank you for installing AnitaMate! A few brew profiles come pre-installed for when your
            machine is configured.
          </Trans>
        ) : (
          <Trans>
            Thank you for installing AnitaMate! A few profiles come pre-installed so you can start
            right away, from a classic 9 bar shot to lever-style pressure curves. Tap one to select
            it.
          </Trans>
        )}
      </Note>
      {featured.length > 0 && (
        <div className='mt-4 pl-5' role='radiogroup' aria-label={t`Selected profile`}>
          {featured.map(profile => (
            <ListRow
              key={profile.id}
              role='radio'
              aria-checked={profile.selected ? 'true' : 'false'}
              selected={!!profile.selected}
              onClick={() => selectProfile(profile.id)}
            >
              <span className='font-display text-ink block truncate text-[22px] leading-[1.2]'>
                {profile.label}
              </span>
              {profile.description && (
                <span className='text-caption text-roast mt-1 block truncate font-medium'>
                  {profile.description}
                </span>
              )}
            </ListRow>
          ))}
        </div>
      )}
      <h2 className='text-h3 text-ink m-0 mt-10'>
        <Trans>Learn more</Trans>
      </h2>
      <Note className='mt-2'>
        <Trans>The guides explain how to use and configure AnitaMate.</Trans>
      </Note>
      <Links className='mt-4'>
        <TextLink
          href='https://docs.gaggimate.eu/docs/usage-touchscreen/'
          target='_blank'
          rel='noreferrer'
        >
          {t`Touch screen guide`}
        </TextLink>
        <TextLink href='https://docs.gaggimate.eu/docs/profiles/' target='_blank' rel='noreferrer'>
          {t`Creating profiles`}
        </TextLink>
      </Links>
      <Caption className='mt-6 font-medium'>
        <Trans>You can run this wizard again any time from Settings, System.</Trans>
      </Caption>
      {configureLater && <MachineSetupReminder reconnect={!!joinSsid} />}
    </div>
  );
}

function MachineSetupReminder({ reconnect }) {
  return (
    <div className='mt-6'>
      <InfoNote tone='warning' title={<Trans>Configure your machine before you use it</Trans>}>
        {reconnect ? (
          <Trans>
            After the restart, reconnect to your Wi-Fi network and open Settings, Machine to
            configure your machine.
          </Trans>
        ) : (
          <Trans>Open Settings, Machine to configure your machine.</Trans>
        )}
      </InfoNote>
    </div>
  );
}

// Shown after saving Wi-Fi: the machine restarts onto the home network and this page loses its connection.
function JoiningWifi({ ssid, configureLater }) {
  const host = `${getCachedSettings()?.mdnsName || 'gaggimate'}.local`;
  return (
    <div className='max-w-form mx-auto w-full'>
      <h1 className='text-h1-sm desk:text-h1 text-ink m-0'>
        <Trans>AnitaMate is joining {ssid}</Trans>
      </h1>
      <Note className='mt-4'>
        <Trans>
          The machine restarts and connects to your network. Connect this device to {ssid} as well,
          then open <span className='text-ink'>http://{host}</span> or scan the QR code on the
          machine's display.
        </Trans>
      </Note>
      <Note className='mt-3'>
        <Trans>
          If it can't connect, AnitaMate opens its own network again so you can correct the password
          in the settings.
        </Trans>
      </Note>
      {configureLater && <MachineSetupReminder reconnect />}
    </div>
  );
}

export function SetupWizard() {
  const { t } = useLingui();
  const location = useLocation();
  const pluginForm = usePluginForm();
  const [offerWifi] = useState(() => getCachedSettings()?.apMode === true);
  const [configureLater, setConfigureLater] = useState(
    () => parseSetupStep(getCachedSettings()?.setupStep).configureLater,
  );
  const [step, setStep] = useState(() => {
    const saved = getCachedSettings();
    const progress = parseSetupStep(saved?.setupStep);
    const order = setupSteps(offerWifi, progress.configureLater);
    return saved?.machineHardwareReady === false && !progress.configureLater
      ? 0
      : Math.max(0, order.indexOf(progress.step));
  });
  const [machineSaved, setMachineSaved] = useState(
    () =>
      !!getCachedSettings()?.setupStep &&
      getCachedSettings()?.setupStep !== 'machine' &&
      getCachedSettings()?.machineHardwareReady !== false,
  );
  const [busy, setBusy] = useState(false);
  const [error, setError] = useState(false);
  const [wifi, setWifi] = useState({ selected: null, ssid: '', secure: false, password: '' });
  const [joining, setJoining] = useState(null);

  // Plugins switched on by the last applied preset; another preset (or a custom machine) resets them first
  const [presetPlugins, setPresetPlugins] = useState([]);
  const applyPresetPlugins = preset => {
    setConfigureLater(false);
    setMachineSaved(true);
    const next = preset?.plugins || [];
    const changes = Object.fromEntries([
      ...presetPlugins.map(key => [key, pluginForm.initial[key]]),
      ...next.map(key => [key, true]),
    ]);
    pluginForm.setFields(changes);
    setPresetPlugins(next);
  };

  const stepIds = setupSteps(offerWifi, configureLater);
  const stepLabels = {
    tests: t`Testing`,
    machine: t`Machine`,
    plugins: t`Plugins`,
    wifi: t`Wi-Fi`,
    done: t`Done`,
  };
  const current = stepIds[Math.min(step, stepIds.length - 1)];
  const headlines = {
    machine: t`Which machine is AnitaMate in?`,
    tests: t`Is everything wired up?`,
    plugins: t`What should AnitaMate connect to?`,
    wifi: t`Which Wi-Fi should AnitaMate join?`,
    done: configureLater ? t`AnitaMate is installed` : t`Ready for the first shot`,
  };

  const savePlugins = async () => {
    const fields = Object.fromEntries(PLUGIN_KEYS.map(key => [key, pluginForm.formData[key]]));
    fields.autowakeupSchedules = serializeAutoWakeupSchedules(pluginForm.schedules);
    await postSettings(fields);
  };

  // Only new Wi-Fi credentials restart the machine; boot-time plugins load on the next power-up
  const joinWifi = offerWifi && !!wifi.ssid;
  const pluginsPending =
    !joinWifi &&
    BOOT_PLUGIN_KEYS.some(key => !!pluginForm.formData[key] && !pluginForm.initial[key]);

  const finish = async () => {
    setBusy(true);
    setError(false);
    try {
      await postSettings({
        setupDone: true,
        setupStep: savedSetupStep('done', configureLater),
        ...(joinWifi
          ? { wifiSsid: wifi.ssid, wifiPassword: wifi.secure ? wifi.password : '' }
          : {}),
        ...(joinWifi ? { restart: 1 } : {}),
      });
      if (joinWifi) {
        setJoining(wifi.ssid);
        return;
      }
      setupNeeded.value = false;
      location.route(configureLater ? '/settings/machine' : '/profiles');
    } catch {
      setError(true);
    } finally {
      setBusy(false);
    }
  };

  const skip = async (target = '/') => {
    try {
      await postSettings({ setupDone: true });
    } catch {
      // Still let the user in; the wizard shows again next time.
    }
    setupNeeded.value = false;
    location.route(target);
  };

  const skipWifi = () => {
    setWifi({ selected: null, ssid: '', secure: false, password: '' });
    return next();
  };

  const configureMachineLater = async () => {
    if (busy) return;
    setBusy(true);
    setError(false);
    try {
      await postSettings({ setupStep: savedSetupStep('plugins', true) });
      setConfigureLater(true);
      setMachineSaved(false);
      setStep(1);
    } catch {
      setError(true);
    } finally {
      setBusy(false);
    }
  };

  const next = async () => {
    if (current === 'plugins' && (pluginForm.loading || pluginForm.loadError || pluginForm.saving))
      return;
    if (current === 'plugins') {
      setBusy(true);
      setError(false);
      try {
        await savePlugins();
      } catch {
        setError(true);
        setBusy(false);
        return;
      }
      setBusy(false);
    }
    try {
      await postSettings({ setupStep: savedSetupStep(stepIds[step + 1], configureLater) });
    } catch {
      setError(true);
      return;
    }
    setStep(step + 1);
  };

  if (joining) return <JoiningWifi ssid={joining} configureLater={configureLater} />;

  const steps = stepIds.map(id => ({ id, label: stepLabels[id] }));
  const continueDisabled =
    busy ||
    pluginForm.saving ||
    (current === 'plugins' && (pluginForm.loading || !!pluginForm.loadError)) ||
    (current === 'machine' && !machineSaved) ||
    (current === 'wifi' && !isWifiChoiceValid(wifi));

  return (
    <div className='max-w-form mx-auto w-full'>
      <div className='mb-8 flex items-baseline justify-end'>
        {current !== 'done' && (
          <TextLink disabled={busy || pluginForm.saving} onClick={() => skip()}>
            {t`Skip setup`}
          </TextLink>
        )}
      </div>
      <StepRuler
        steps={steps}
        current={Math.min(step, stepIds.length - 1)}
        ariaLabel={t`Setup steps`}
      />
      <h1 className='text-h1-sm desk:text-h1 text-ink m-0 mt-10 mb-6'>{headlines[current]}</h1>

      {current === 'tests' && <TestStep />}
      {current === 'machine' && (
        <MachineStep
          onSaved={applyPresetPlugins}
          onDirty={() => setMachineSaved(false)}
          onConfigure={configureMachineLater}
        />
      )}
      {current === 'plugins' && <PluginsStep form={pluginForm} />}
      {current === 'wifi' && <WifiStep wifi={wifi} onChange={setWifi} />}
      {current === 'done' && (
        <FinishStep
          joinSsid={joinWifi ? wifi.ssid : null}
          pluginsPending={pluginsPending}
          configureLater={configureLater}
        />
      )}

      {error && (
        <div className='mt-6'>
          <InfoNote tone='error' title={t`Saving failed`}>
            <Trans>Check the connection to your machine and try again.</Trans>
          </InfoNote>
        </div>
      )}

      <div className='mt-12 flex flex-wrap items-center gap-x-6 gap-y-3'>
        {current !== 'done' ? (
          <Pill disabled={continueDisabled} onClick={next}>
            {busy ? t`Saving` : t`Continue`}
          </Pill>
        ) : (
          <Pill disabled={busy} onClick={finish}>
            {busy ? t`Saving` : joinWifi ? t`Finish and restart` : t`Start brewing`}
          </Pill>
        )}
        {step > 0 && (
          <TextLink disabled={busy || pluginForm.saving} onClick={() => setStep(step - 1)}>
            {t`Back`}
          </TextLink>
        )}
        {current === 'wifi' && <TextLink onClick={skipWifi}>{t`Skip`}</TextLink>}
      </div>
    </div>
  );
}
