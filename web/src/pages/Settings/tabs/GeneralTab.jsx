import { useState } from 'preact/hooks';
import { computed } from '@preact/signals';
import { Trans, useLingui } from '@lingui/react/macro';
import { grindAvailable } from '../../../utils/grind.js';
import { timezones } from '../../../config/zones.js';
import { isApp } from '../../../app/platform.js';
import { machine } from '../../../services/ApiService.js';
import { WARNING_LEVELS, WARNINGS } from '../../../utils/warnings.js';
import { AUTO_LOCALE, LOCALES, getStoredLocale, setLocale } from '../../../i18n.js';
import { Field, Input, Select, Toggle } from '../../../ui/Field.jsx';
import { Choice } from '../../../ui/Tabs.jsx';
import { TextLink } from '../../../ui/Controls.jsx';
import { Links, Note, PasswordInput, Section } from '../../../ui/settings/parts.jsx';

const pressureAvailable = computed(() => machine.value.capabilities.pressure);
const headless = computed(() => !!machine.value.capabilities.headless);

const FLUSH_DURATION_STEPS = [0, 5, 10, 15, 20];

// The grinder (round 13): its name and the dial position now, so the screen can say after a shot where to turn it
// ("Finer: 12 to 10.5"). Seconds per dial unit is learned from shots at different positions; New beans forgets it.
function GrinderSection({ form, set }) {
  const { t } = useLingui();
  const [note, setNote] = useState('');
  const shots = Number(form.grindShots || 0);
  // One field at a time, as soon as it is committed (not with the page's Save): the device keeps learning these.
  const post = async (key, value) => {
    const body = new FormData();
    body.append(key, String(value));
    const response = await fetch('/api/settings', { method: 'POST', body });
    if (!response.ok) {
      setNote(t`Could not save, try again`);
      return null;
    }
    const data = await response.json();
    for (const k of ['grinderModel', 'grindSetting', 'grindSecondsPerUnit', 'grindShots'])
      set(k, data[k]);
    setNote(t`Saved`);
    return data;
  };
  const newBeans = async () => {
    if (await post('grindReset', 1)) setNote(t`Forgotten: the next shots teach it again`);
  };
  return (
    <Section
      title={t`Grinder`}
      help={t`Set the dial position you grind at. After a shot that ran fast or slow, the screen says where to turn the dial; tap Set there once you have turned it. Each field saves on its own.`}
    >
      <Field label={t`Model`}>
        {id => (
          <Input
            id={id}
            maxLength={40}
            value={form.grinderModel ?? ''}
            onInput={e => set('grinderModel', e.currentTarget.value)}
            onChange={e => post('grinderModel', e.currentTarget.value)}
          />
        )}
      </Field>
      <Field
        label={t`Dial now`}
        help={t`1 to 12, lower is finer. Four dots between two numbers: each dot is 0.2 (7.4 = two dots past 7). 0 = not set.`}
      >
        {id => (
          <Input
            id={id}
            type='number'
            step='0.1'
            min='0'
            max='12'
            inputMode='decimal'
            value={form.grindSetting ?? ''}
            onInput={e => set('grindSetting', e.currentTarget.value)}
            onChange={e => post('grindSetting', e.currentTarget.value)}
          />
        )}
      </Field>
      <Field
        label={t`Seconds per dial number`}
        help={
          shots > 1
            ? t`Learned from your shots (${shots} so far)`
            : t`A starting guess; it learns from shots at different positions`
        }
      >
        {id => (
          <Input
            id={id}
            type='number'
            step='0.5'
            min='1'
            max='40'
            inputMode='decimal'
            unit='s'
            value={form.grindSecondsPerUnit ?? ''}
            onInput={e => set('grindSecondsPerUnit', e.currentTarget.value)}
            onChange={e => post('grindSecondsPerUnit', e.currentTarget.value)}
          />
        )}
      </Field>
      <Field label={t`New beans`} help={note || t`Forget what it learned, for a new coffee`}>
        {() => <TextLink onClick={newBeans}>{t`Start again`}</TextLink>}
      </Field>
    </Section>
  );
}

// UI language, stored per browser or phone; "Automatic" follows the system language.
function LanguageField() {
  const { t } = useLingui();
  const [value, setValue] = useState(getStoredLocale);
  return (
    <Field label={t`Language`} help={t`For this browser only`}>
      {(id, helpId) => (
        <Select
          id={id}
          aria-describedby={helpId}
          width={240}
          value={value}
          onChange={async e => {
            setValue(e.currentTarget.value);
            await setLocale(e.currentTarget.value);
            // Messages are resolved when components render, so reload to apply everywhere.
            window.location.reload();
          }}
        >
          <option value={AUTO_LOCALE}>{t`Automatic`}</option>
          {LOCALES.map(l => (
            <option key={l.code} value={l.code}>
              {l.label}
            </option>
          ))}
        </Select>
      )}
    </Field>
  );
}

function StandbyAfterField({ form, set }) {
  const { t } = useLingui();
  return (
    <Field label={t`Standby after`} help={t`No activity on the machine`}>
      {(id, helpId) => (
        <Input
          id={id}
          name='standbyTimeout'
          aria-describedby={helpId}
          type='number'
          inputMode='numeric'
          unit='s'
          placeholder='0'
          value={form.standbyTimeout ?? ''}
          onInput={e => set('standbyTimeout', e.currentTarget.value)}
        />
      )}
    </Field>
  );
}

export function GeneralTab({ form, set, profiles }) {
  const { t } = useLingui();
  const [showWifiPassword, setShowWifiPassword] = useState(false);
  const [showApPassword, setShowApPassword] = useState(false);
  // Snap legacy free-form values onto the 5 s steps the panel offers.
  const flushDuration = Math.min(20, Math.round(Number(form.flushDuration ?? 5) / 5) * 5);
  const showGrindDelay = grindAvailable(form, machine.value.capabilities);
  const standbyOn = !!form.standbyDisplayEnabled;

  return (
    <div className='desk:gap-12 flex flex-col gap-10'>
      {!headless.value && (
        <Section title={t`Display`}>
          <Field label={t`Brightness`} help={t`Main and standby, 1 to 16`}>
            {(id, helpId) => (
              <>
                <Input
                  id={id}
                  name='mainBrightness'
                  aria-describedby={helpId}
                  aria-label={t`Main brightness`}
                  type='number'
                  inputMode='numeric'
                  width={84}
                  min='1'
                  max='16'
                  placeholder='16'
                  value={form.mainBrightness ?? ''}
                  onInput={e => set('mainBrightness', e.currentTarget.value)}
                />
                <Input
                  name='standbyBrightness'
                  aria-label={t`Standby brightness`}
                  type='number'
                  inputMode='numeric'
                  width={84}
                  min='0'
                  max='16'
                  placeholder='8'
                  disabled={!standbyOn}
                  value={standbyOn ? (form.standbyBrightness ?? '') : 0}
                  onInput={e => set('standbyBrightness', e.currentTarget.value)}
                />
              </>
            )}
          </Field>
          <Field
            label={t`Rotate screen 180°`}
            help={t`For a screen mounted upside down. Applies right away.`}
          >
            {id => (
              <Toggle
                id={id}
                checked={!!form.displayRotated}
                onChange={value => set('displayRotated', value)}
              />
            )}
          </Field>
          <Field
            label={t`Always-on display`}
            help={t`Shows a dim clock while the machine is off. Off keeps the screen dark until you touch it.`}
          >
            {id => (
              <Toggle
                id={id}
                checked={standbyOn}
                onChange={value => set('standbyDisplayEnabled', value)}
              />
            )}
          </Field>
          <Field label={t`Dim after`} help={t`Time in standby before the screen dims`}>
            {(id, helpId) => (
              <Input
                id={id}
                name='standbyBrightnessTimeout'
                aria-describedby={helpId}
                type='number'
                inputMode='numeric'
                unit='s'
                min='1'
                placeholder='60'
                value={form.standbyBrightnessTimeout ?? ''}
                onInput={e => set('standbyBrightnessTimeout', e.currentTarget.value)}
              />
            )}
          </Field>
          <StandbyAfterField form={form} set={set} />
          {pressureAvailable.value && (
            <Field
              label={t`While brewing, show`}
              help={t`The chart is not shown for utility profiles`}
            >
              <Choice
                ariaLabel={t`While brewing, show`}
                value={Number(form.statusDisplayMode ?? 0)}
                onChange={value => set('statusDisplayMode', value)}
                className='gap-[22px]'
                items={[
                  { value: 0, label: t`Progress` },
                  { value: 1, label: t`Chart` },
                ]}
              />
            </Field>
          )}
          <Field label={t`Screen theme`}>
            <Choice
              ariaLabel={t`Screen theme`}
              value={Number(form.themeMode ?? 0)}
              onChange={value => set('themeMode', value)}
              className='gap-[22px]'
              items={[
                { value: 1, label: t({ message: 'Light', context: 'theme' }) },
                { value: 0, label: t({ message: 'Dark', context: 'theme' }) },
              ]}
            />
          </Field>
        </Section>
      )}

      <Section title={t`Machine on start`}>
        <Field label={t`Start in`}>
          <Choice
            ariaLabel={t`Start in`}
            value={form.startupMode === 'brew' ? 'brew' : 'standby'}
            onChange={value => set('startupMode', value)}
            className='gap-[22px]'
            items={[
              { value: 'brew', label: t({ message: 'Brew', context: 'machine mode' }) },
              { value: 'standby', label: t({ message: 'Standby', context: 'machine mode' }) },
            ]}
          />
        </Field>
        <Field label={t`Startup profile`}>
          {id => (
            <Select
              id={id}
              name='startupProfile'
              width={240}
              value={form.startupProfile || ''}
              onChange={e => set('startupProfile', e.currentTarget.value)}
            >
              <option value=''>{t`Last used profile`}</option>
              {profiles.map(profile => (
                <option key={profile.id} value={profile.id}>
                  {profile.label}
                </option>
              ))}
            </Select>
          )}
        </Field>
        <Field
          label={t`Flush for`}
          help={t`How long Flush runs when you tap it. Hold runs it until you tap Stop, at most 60 seconds.`}
        >
          {(id, helpId) => (
            <Select
              id={id}
              name='flushDuration'
              aria-describedby={helpId}
              value={flushDuration}
              onChange={e => set('flushDuration', e.currentTarget.value)}
            >
              {FLUSH_DURATION_STEPS.map(step => (
                <option key={step} value={step}>
                  {step === 0 ? t({ message: 'Hold', context: 'flush duration' }) : `${step} s`}
                </option>
              ))}
            </Select>
          )}
        </Field>
        {headless.value && <StandbyAfterField form={form} set={set} />}
      </Section>

      <GrinderSection form={form} set={set} />

      <Section
        title={t`Predictive scale delay`}
        help={t`Stops the shot a little early, from the flow rate, so drips and control delays still land on target.`}
      >
        <Field label={t`Adjust automatically`}>
          {id => (
            <Toggle
              id={id}
              checked={!!form.delayAdjust}
              onChange={value => set('delayAdjust', value)}
            />
          )}
        </Field>
        <Field label={t({ message: 'Brew', context: 'predictive scale delay' })}>
          {id => (
            <Input
              id={id}
              name='brewDelay'
              type='number'
              step='any'
              inputMode='decimal'
              unit='ms'
              placeholder='0'
              value={form.brewDelay ?? ''}
              onInput={e => set('brewDelay', e.currentTarget.value)}
            />
          )}
        </Field>
        {showGrindDelay && (
          <Field label={t({ message: 'Grind', context: 'predictive scale delay' })}>
            {id => (
              <Input
                id={id}
                name='grindDelay'
                type='number'
                step='any'
                inputMode='decimal'
                unit='ms'
                placeholder='0'
                value={form.grindDelay ?? ''}
                onInput={e => set('grindDelay', e.currentTarget.value)}
              />
            )}
          </Field>
        )}
      </Section>

      <Section title={t`Network and time`}>
        <Field label={t`Wi-Fi network`}>
          {id => (
            <Input
              id={id}
              name='wifiSsid'
              type='text'
              width={240}
              autoComplete='off'
              autoCapitalize='off'
              spellcheck={false}
              placeholder={t`Wi-Fi SSID`}
              value={form.wifiSsid ?? ''}
              onInput={e => set('wifiSsid', e.currentTarget.value)}
            />
          )}
        </Field>
        <Field label={t`Wi-Fi password`}>
          {id => (
            <PasswordInput
              id={id}
              name='wifiPassword'
              shown={showWifiPassword}
              onToggle={() => setShowWifiPassword(!showWifiPassword)}
              showLabel={t`Show`}
              hideLabel={t`Hide`}
              width={184}
              value={form.wifiPassword ?? ''}
              onInput={e => set('wifiPassword', e.currentTarget.value)}
            />
          )}
        </Field>
        <Field
          label={t`Hotspot password`}
          help={t`For the AnitaMate network when no Wi-Fi is set up. At least 8 characters.`}
        >
          {(id, helpId) => (
            <PasswordInput
              id={id}
              name='apPassword'
              aria-describedby={helpId}
              shown={showApPassword}
              onToggle={() => setShowApPassword(!showApPassword)}
              showLabel={t`Show`}
              hideLabel={t`Hide`}
              width={184}
              minLength={8}
              maxLength={63}
              value={form.apPassword ?? ''}
              onInput={e => set('apPassword', e.currentTarget.value)}
            />
          )}
        </Field>
        <Field label={t`Hostname`} help={t`The machine answers at this name with .local`}>
          {(id, helpId) => (
            <Input
              id={id}
              name='mdnsName'
              aria-describedby={helpId}
              type='text'
              width={240}
              autoComplete='off'
              autoCapitalize='off'
              spellcheck={false}
              placeholder={t`Hostname`}
              value={form.mdnsName ?? ''}
              onInput={e => set('mdnsName', e.currentTarget.value)}
            />
          )}
        </Field>
        <Field label={t`Time zone`}>
          {id => (
            <Select
              id={id}
              name='timezone'
              width={240}
              value={form.timezone ?? ''}
              onChange={e => set('timezone', e.currentTarget.value)}
            >
              {timezones.map(tz => (
                <option key={tz} value={tz}>
                  {tz}
                </option>
              ))}
            </Select>
          )}
        </Field>
        <Field label={t`24-hour clock`}>
          {id => (
            <Toggle
              id={id}
              checked={!!form.clock24hFormat}
              onChange={value => set('clock24hFormat', value)}
            />
          )}
        </Field>
      </Section>

      {isApp ? (
        <Section title={t`This phone`}>
          <Note className='mx-auto mt-2 text-center'>
            <Trans>Settings for this phone, like notifications, are in the app settings.</Trans>
          </Note>
          <Links className='mt-4'>
            <TextLink href='/app-settings'>{t`App settings`}</TextLink>
          </Links>
        </Section>
      ) : (
        <Section title={t`Web`}>
          <LanguageField />
        </Section>
      )}

      <Section
        title={t`Warnings`}
        help={t`Warnings show on the display. An error also asks for confirmation before a brew starts.`}
      >
        {WARNINGS.map(w => (
          <Field key={w.key} label={w.label}>
            <Choice
              ariaLabel={w.label}
              value={Number(form[w.settingKey] ?? 1)}
              onChange={value => set(w.settingKey, value)}
              className='gap-[22px]'
              items={WARNING_LEVELS.map(level => ({ value: level.value, label: level.label }))}
            />
          </Field>
        ))}
      </Section>
    </div>
  );
}
