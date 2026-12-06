import { useContext, useEffect, useState } from 'preact/hooks';
import { Trans, useLingui } from '@lingui/react/macro';
import homekitImage from '../../assets/homekit.png';
import { ApiServiceContext } from '../../services/ApiService.js';
import { useProfileList } from '../../services/hooks.js';
import { Field, Input, Select } from '../../ui/Field.jsx';
import { TextLink } from '../../ui/Controls.jsx';
import { Caption, Links, Note, PasswordInput, Section } from '../../ui/settings/parts.jsx';
import SmartDoseSettings from './SmartDoseSettings.jsx';

const MAHLKONIG_MIN_RECIPES = 4;

// Profile per grinder recipe slot, stored as "r1,r2,..."; the grinder reports only the recipe number.
function MahlkonigRecipeProfiles({ form, set }) {
  const { t } = useLingui();
  const apiService = useContext(ApiServiceContext);
  const [lastRecipe, setLastRecipe] = useState(null);
  const { profiles: allProfiles } = useProfileList();
  const profiles = allProfiles.filter(p => !p.utility);
  const mapped = String(form.mahlkonigRecipeProfiles || '').split(',');
  const count = Math.max(MAHLKONIG_MIN_RECIPES, mapped.length, lastRecipe || 0);
  const recipes = Array.from({ length: count }, (_, i) => i + 1);

  useEffect(() => {
    apiService
      .request({ tp: 'req:mahlkonig:status' })
      .then(res => setLastRecipe(res.grind?.recipe || null))
      .catch(() => setLastRecipe(null));
  }, [apiService]);

  const setProfile = (recipe, value) => {
    const next = recipes.map(r => (r === recipe ? value : (mapped[r - 1] ?? '')));
    while (next.length > MAHLKONIG_MIN_RECIPES && !next[next.length - 1]) next.pop();
    set('mahlkonigRecipeProfiles', next.join(','));
  };

  return (
    <div className='pt-2'>
      {recipes.map(recipe => {
        const value = mapped[recipe - 1] ?? '';
        const missing = value && profiles.length > 0 && !profiles.some(p => p.id === value);
        return (
          <Field key={recipe} label={t`Recipe ${recipe}`}>
            {id => (
              <Select
                id={id}
                width={240}
                value={value}
                onChange={e => setProfile(recipe, e.currentTarget.value)}
              >
                <option value=''>{t`Keep selected profile`}</option>
                {missing && <option value={value}>{t`Deleted profile`}</option>}
                {profiles.map(p => (
                  <option key={p.id} value={p.id}>
                    {p.label}
                  </option>
                ))}
              </Select>
            )}
          </Field>
        );
      })}
      <Note className='mx-auto pt-1 text-center'>
        {lastRecipe
          ? t`Your grinder last ground recipe ${lastRecipe}.`
          : t`Grind once with GbS to see which recipe number your grinder reports.`}{' '}
        <Trans>The profile's dose is saved to the shot history.</Trans>
      </Note>
    </div>
  );
}

const DAY_INDEXES = [0, 1, 2, 3, 4, 5, 6];

/** Days of a wake-up time as letters: on = cream with the cream dot (like Tabs), off = latte. */
function DayWords({ days, onToggle, disabled }) {
  const { t } = useLingui();
  const names = [
    t`Monday`,
    t`Tuesday`,
    t`Wednesday`,
    t`Thursday`,
    t`Friday`,
    t`Saturday`,
    t`Sunday`,
  ];
  const letters = [
    t({ message: 'M', context: 'Monday, one letter' }),
    t({ message: 'T', context: 'Tuesday, one letter' }),
    t({ message: 'W', context: 'Wednesday, one letter' }),
    t({ message: 'T', context: 'Thursday, one letter' }),
    t({ message: 'F', context: 'Friday, one letter' }),
    t({ message: 'S', context: 'Saturday, one letter' }),
    t({ message: 'S', context: 'Sunday, one letter' }),
  ];
  return (
    <div className='flex items-baseline' role='group' aria-label={t`Days of the week`}>
      {DAY_INDEXES.map(i => (
        <button
          key={i}
          type='button'
          aria-pressed={days[i] ? 'true' : 'false'}
          aria-label={names[i]}
          title={names[i]}
          disabled={disabled}
          className={`relative inline-flex h-11 w-8 items-center justify-center border-0 bg-transparent p-0 font-sans text-[16px] ${
            days[i] ? 'text-cream' : 'text-latte'
          } disabled:opacity-50`}
          onClick={() => onToggle(i)}
        >
          {letters[i]}
          {days[i] && (
            <span
              aria-hidden='true'
              className='bg-cream absolute bottom-[5px] left-1/2 h-[4px] w-[4px] -translate-x-1/2 rounded-full'
            />
          )}
        </button>
      ))}
    </div>
  );
}

function WakeupSchedules({ enabled, schedules, setSchedules }) {
  const { t } = useLingui();
  const updateSchedule = (index, patch) =>
    setSchedules(schedules.map((s, i) => (i === index ? { ...s, ...patch } : s)));
  return (
    <div className='pt-1'>
      {schedules.map((schedule, index) => (
        <Field
          key={index}
          label={schedules.length > 1 ? t`Time ${index + 1}` : t`Time`}
          layout='row'
        >
          {id => (
            <>
              <Input
                id={id}
                type='time'
                width={124}
                value={schedule.time}
                disabled={!enabled}
                onInput={e => updateSchedule(index, { time: e.currentTarget.value })}
              />
              <DayWords
                days={schedule.days}
                disabled={!enabled}
                onToggle={day =>
                  updateSchedule(index, {
                    days: schedule.days.map((d, i) => (i === day ? !d : d)),
                  })
                }
              />
              {schedules.length > 1 && (
                <TextLink
                  tone='danger'
                  disabled={!enabled}
                  onClick={() => setSchedules(schedules.filter((_, i) => i !== index))}
                >
                  {t`Remove`}
                </TextLink>
              )}
            </>
          )}
        </Field>
      ))}
      <Links className='py-2'>
        <TextLink
          disabled={!enabled}
          onClick={() =>
            setSchedules([
              ...schedules,
              { time: '07:00', days: [true, true, true, true, true, true, true] },
            ])
          }
        >
          {t`Add a time`}
        </TextLink>
      </Links>
    </div>
  );
}

function TextField({
  name,
  label,
  help,
  form,
  set,
  type = 'text',
  placeholder,
  unit,
  width = 240,
}) {
  return (
    <Field label={label} help={help}>
      {(id, helpId) => (
        <Input
          id={id}
          name={name}
          aria-describedby={helpId}
          type={type}
          inputMode={type === 'number' ? 'numeric' : undefined}
          autoComplete='off'
          autoCapitalize='off'
          spellcheck={false}
          width={width}
          unit={unit}
          placeholder={placeholder}
          value={form[name] ?? ''}
          onInput={e => set(name, e.currentTarget.value)}
        />
      )}
    </Field>
  );
}

/**
 * Every plugin as a settings section with its switch on the title row; fields appear when it is
 * on (spec 5.6). Shared by Settings > Plugins and the setup wizard.
 *
 * @param {object} props
 * @param {object} props.form settings values
 * @param {(key: string, value: any) => void} props.set
 * @param {{time: string, days: boolean[]}[]} props.schedules
 * @param {(schedules: object[]) => void} props.setSchedules
 * @param {(key: string, value: any, settings: object) => void} props.onSmartDoseSaved
 * @param {(saving: boolean) => void} props.onSmartDoseSaving
 * @param {boolean} [props.settingsDisabled]
 */
export function PluginCard({
  form,
  set,
  schedules,
  setSchedules,
  onSmartDoseSaved,
  onSmartDoseSaving,
  settingsDisabled,
}) {
  const { t } = useLingui();
  const [showHaPassword, setShowHaPassword] = useState(false);
  const toggle = (key, label) => ({
    checked: !!form[key],
    onChange: value => set(key, value),
    ariaLabel: label,
  });

  return (
    <div className='desk:gap-12 flex flex-col gap-10'>
      <Section
        title={t`Wake up on a schedule`}
        toggle={toggle('autowakeupEnabled', t`Wake up on a schedule`)}
        help={t`Switches the machine to brew mode at the times you set.`}
      >
        {form.autowakeupEnabled && (
          <WakeupSchedules
            enabled={!!form.autowakeupEnabled}
            schedules={schedules}
            setSchedules={setSchedules}
          />
        )}
      </Section>

      <Section title='HomeKit' toggle={toggle('homekit', t`HomeKit`)}>
        {form.homekit && (
          <div className='flex flex-col items-center gap-5 pt-3 text-center'>
            {/* The black-on-white code label, drawn cream on a cream 7 % disc. */}
            <span className='flex h-[220px] w-[220px] items-center justify-center rounded-full bg-[rgb(246_232_216/0.07)]'>
              <img
                src={homekitImage}
                alt={t`HomeKit setup code`}
                className='h-auto w-[160px] opacity-90 mix-blend-screen invert'
              />
            </span>
            <Note className='text-balance'>
              <Trans>
                Open the Home app on your iPhone or iPad, choose Add Accessory and enter the setup
                code above.
              </Trans>
            </Note>
          </div>
        )}
      </Section>

      <Section title={t`Boiler refill`} toggle={toggle('boilerFillActive', t`Boiler refill`)}>
        {form.boilerFillActive && (
          <>
            <TextField
              name='startupFillTime'
              label={t`On start`}
              form={form}
              set={set}
              type='number'
              unit='s'
              width={140}
              placeholder='0'
            />
            <TextField
              name='steamFillTime'
              label={t`After steam`}
              form={form}
              set={set}
              type='number'
              unit='s'
              width={140}
              placeholder='0'
            />
          </>
        )}
      </Section>

      <Section
        title={t`Smart grind`}
        toggle={toggle('smartGrindActive', t`Smart grind`)}
        help={t`Switches a Tasmota plug to turn the grinder off once the target is reached.`}
      >
        {form.smartGrindActive && (
          <>
            <TextField
              name='smartGrindIp'
              label={t`Tasmota address`}
              form={form}
              set={set}
              placeholder='192.168.1.50'
            />
            <Field label={t({ message: 'Mode', context: 'smart grind mode' })}>
              {id => (
                <Select
                  id={id}
                  name='smartGrindMode'
                  width={280}
                  value={form.smartGrindMode?.toString() ?? '0'}
                  onChange={e => set('smartGrindMode', e.currentTarget.value)}
                >
                  <option value='0'>{t`Turn off at target`}</option>
                  <option value='1'>{t`Toggle off and on at target`}</option>
                  <option value='2'>{t`Turn on at start, off at target`}</option>
                </Select>
              )}
            </Field>
          </>
        )}
      </Section>

      <Section
        title='Mahlkönig E64 WS Grind-by-Sync'
        toggle={toggle('mahlkonigActive', t`Mahlkönig E64 WS Grind-by-Sync`)}
        help={t`Lets an E64 WS start shots with its knob and dial in its grind from the shot time and weight. A grind selects the profile mapped to its recipe, and the grinder's target weight replaces that profile's weight target. Save and restart to apply.`}
      >
        {form.mahlkonigActive && (
          <div>
            <Field
              label={t`Machine address for the grinder`}
              help={t`The grinder reaches AnitaMate here, so both must share a network (the E64 WS is 2.4 GHz only) and the address must not change: reserve it in your router.`}
            >
              <span className='font-display text-figure-sm text-cream'>
                {form.deviceIp || t`Not on Wi-Fi`}
              </span>
            </Field>
            <Note className='mx-auto pt-2 text-center'>
              <Trans>
                Pairing: AnitaMate shows up to the grinder as a Xenia machine. On the grinder, open
                Settings, Connectivity, Machine To Machine, turn on Enable Xenia and type the
                address above into Configuration. Automatic discovery does not find AnitaMate.
              </Trans>
            </Note>
            <Note className='mx-auto pt-3 text-center'>
              <Trans>
                Brewing: recipes with GbS on report each grind here; pressing the knob afterwards
                starts the shot.
              </Trans>
            </Note>
            <MahlkonigRecipeProfiles form={form} set={set} />
            <Caption className='mx-auto max-w-[60ch] pt-3 text-center'>
              <Trans>
                AnitaMate is not affiliated with, endorsed by or supported by Mahlkönig or its
                parent company, the Hemro Group. Mahlkönig, E64 WS, Grind-by-Sync and Xenia are
                trademarks of their respective owners.
              </Trans>
            </Caption>
          </div>
        )}
      </Section>

      <SmartDoseSettings
        formData={form}
        onSaved={onSmartDoseSaved}
        onSaving={onSmartDoseSaving}
        disabled={settingsDisabled}
      />

      <Section
        title={t`Home Assistant over MQTT`}
        toggle={toggle('homeAssistant', t`Home Assistant over MQTT`)}
        help={
          <Trans>
            Publishes the machine's state to an MQTT broker, with Home Assistant discovery. For Home
            Assistant, the{' '}
            <a
              className='am-link am-link--inline'
              href='https://github.com/gaggimate/ha-integration'
              target='_blank'
              rel='noreferrer'
            >
              Home Assistant integration
            </a>{' '}
            is the more complete option.
          </Trans>
        }
      >
        {form.homeAssistant && (
          <>
            <TextField
              name='haIP'
              label={t`Broker address`}
              form={form}
              set={set}
              placeholder='192.168.1.10'
            />
            <TextField
              name='haPort'
              label={t`Broker port`}
              form={form}
              set={set}
              type='number'
              width={140}
              placeholder='1883'
            />
            <TextField
              name='haUser'
              label={t`User name`}
              form={form}
              set={set}
              placeholder={t`user`}
            />
            <Field label={t`Password`}>
              {id => (
                <PasswordInput
                  id={id}
                  name='haPassword'
                  shown={showHaPassword}
                  onToggle={() => setShowHaPassword(!showHaPassword)}
                  showLabel={t`Show`}
                  hideLabel={t`Hide`}
                  width={184}
                  placeholder={t`password`}
                  value={form.haPassword ?? ''}
                  onInput={e => set('haPassword', e.currentTarget.value)}
                />
              )}
            </Field>
            <TextField
              name='haTopic'
              label={t`Discovery topic`}
              help={t`Home Assistant listens on homeassistant by default`}
              form={form}
              set={set}
              placeholder='homeassistant'
            />
          </>
        )}
      </Section>
    </div>
  );
}
