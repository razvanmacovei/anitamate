import { useState } from 'preact/hooks';
import { Trans, useLingui } from '@lingui/react/macro';
import { plural } from '@lingui/core/macro';
import { LanguageSelect } from '../components/LanguageSelect.jsx';
import { TextLink } from '../ui/Controls.jsx';
import { Field, Select, Toggle } from '../ui/Field.jsx';
import { PageTitle } from '../ui/PageTitle.jsx';
import { Caption, Section, SectionStack } from '../ui/settings/parts.jsx';
import {
  NOTIFICATION_EVENTS,
  appSettings,
  setUpdateChannel,
  updateNotificationSettings,
} from './appSettings.js';
import { activeMachine, machines, showMachineSetup } from './machines.js';
import { requestNotificationPermission } from './notifications.js';
import { Notice } from './Notice.jsx';
import { nativePlatform } from './platform.js';
import { bundleVersion, checkForUpdate, pendingUpdate } from './updates.js';

// App-only settings stored on the phone; machine settings stay under Device Settings. Drawn like
// Settings (plan 7.7): one centred column, Fraunces section names, Field rows, no cards.
export function AppSettings() {
  const { t } = useLingui();
  const machineCount = machines.value.length;
  const pending = pendingUpdate.value;
  const name = activeMachine.value?.name;
  const [permissionDenied, setPermissionDenied] = useState(false);
  const notifications = appSettings.value.notifications;

  const toggleNotifications = async () => {
    if (notifications.enabled) {
      await updateNotificationSettings({ enabled: false });
      return;
    }
    const granted = await requestNotificationPermission();
    setPermissionDenied(!granted);
    if (granted) await updateNotificationSettings({ enabled: true });
  };

  return (
    <div className='st-body min-w-0'>
      <PageTitle title={t`App Settings`} />
      <SectionStack>
        <Section title={t`Appearance`}>
          <LanguageSelect />
        </Section>

        <Section title={t`Notifications`}>
          <Field
            label={t`Enable notifications`}
            help={plural(machineCount, {
              one: 'Watches # saved machine.',
              other: 'Watches all # saved machines.',
            })}
          >
            {id => (
              <Toggle id={id} checked={notifications.enabled} onChange={toggleNotifications} />
            )}
          </Field>
          <Notice>
            {nativePlatform() === 'ios'
              ? t`iOS only lets AnitaMate stay connected to your machines while the app is open. Notifications stop a few seconds after you switch to another app or lock your phone.`
              : t`While AnitaMate is in the background it keeps watching your machines and shows a permanent “Watching machines” notification. This uses some extra battery.`}
          </Notice>
          {permissionDenied && (
            <Notice variant='warning'>
              <Trans>
                Notifications are blocked. Allow them for AnitaMate in your phone's settings.
              </Trans>
            </Notice>
          )}
          <div className={notifications.enabled ? '' : 'opacity-50'}>
            {NOTIFICATION_EVENTS.map(event => (
              <Field key={event.key} label={event.label} help={event.help}>
                {id => (
                  <Toggle
                    id={id}
                    checked={!!notifications[event.key]}
                    onChange={() =>
                      updateNotificationSettings({ [event.key]: !notifications[event.key] })
                    }
                  />
                )}
              </Field>
            ))}
          </div>
        </Section>

        <Section title={t`Updates`}>
          <Field
            label={t`Update channel`}
            help={t`Nightly gets new features first, built from the same code as the nightly firmware.`}
          >
            {(id, helpId) => (
              <Select
                id={id}
                aria-describedby={helpId}
                width={200}
                value={appSettings.value.updateChannel}
                onChange={async e => {
                  await setUpdateChannel(e.currentTarget.value);
                  checkForUpdate();
                }}
              >
                <option value='stable'>
                  {t({ message: 'Stable', context: 'update channel' })}
                </option>
                <option value='nightly'>
                  {t({ message: 'Nightly', context: 'update channel' })}
                </option>
              </Select>
            )}
          </Field>
          <Caption className='pt-2 text-center'>
            <Trans>Version {bundleVersion}</Trans>
            {pending && (
              <>
                {', '}
                <Trans>{pending} installs the next time you leave the app</Trans>
              </>
            )}
          </Caption>
        </Section>

        <Section title={t`Machines`}>
          <div className='flex flex-col items-center gap-3 text-center'>
            <span className='text-body text-cream'>
              <Trans>
                Connected to <span className=''>{name}</span>
              </Trans>
              {machineCount > 1 && (
                <>
                  {', '}
                  <Trans>{machineCount} saved</Trans>
                </>
              )}
            </span>
            <TextLink onClick={() => (showMachineSetup.value = true)}>
              <Trans>Manage machines</Trans>
            </TextLink>
          </div>
        </Section>
      </SectionStack>
    </div>
  );
}
