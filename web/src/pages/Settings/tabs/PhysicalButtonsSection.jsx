import { useLingui } from '@lingui/react/macro';
import { Field, Select, Toggle } from '../../../ui/Field.jsx';
import { Section } from '../../../ui/settings/parts.jsx';

function ButtonBehaviorField({ name, label, value, set, profiles }) {
  const { t } = useLingui();
  return (
    <Field label={label}>
      {id => (
        <Select
          id={id}
          name={name}
          width={240}
          value={value}
          onChange={e => set(name, e.currentTarget.value)}
        >
          <option value='none'>{t({ message: 'None', context: 'button behavior' })}</option>
          <option value='brew'>{t`Brew button`}</option>
          <option value='steam'>{t`Steam button`}</option>
          <option value='water'>{t`Water button`}</option>
          <option value='flush'>{t({ message: 'Flush', context: 'button behavior' })}</option>
          {profiles.map(p => {
            const profileLabel = p.label;
            return (
              <option key={p.id} value={p.id}>
                {t`Profile: ${profileLabel}`}
              </option>
            );
          })}
        </Select>
      )}
    </Field>
  );
}

export function PhysicalButtonsSection({ form, set, profiles = [] }) {
  const { t } = useLingui();
  return (
    <Section
      title={t`Physical buttons`}
      help={t`What the buttons wired to the buttons header do. Pressing brew and steam together, or a third button wired to both, runs the water behaviour.`}
    >
      <fieldset disabled={!!form.machineProfileSelection} className='m-0 min-w-0 border-0 p-0'>
        <Field
          label={t`Momentary buttons`}
          help={t`For machines with momentary buttons. A momentary button set to Brew or a profile flushes instead when held.`}
        >
          {(id, helpId) => (
            <Toggle
              id={id}
              aria-describedby={helpId}
              checked={!!form.momentaryButtons}
              disabled={!!form.machineProfileSelection}
              onChange={value => set('momentaryButtons', value)}
            />
          )}
        </Field>
      </fieldset>
      <ButtonBehaviorField
        name='button0'
        label={t`Brew button`}
        value={form.button0}
        set={set}
        profiles={profiles}
      />
      <ButtonBehaviorField
        name='button1'
        label={t`Steam button`}
        value={form.button1}
        set={set}
        profiles={profiles}
      />
      <ButtonBehaviorField
        name='button2'
        label={t`Water button`}
        value={form.button2}
        set={set}
        profiles={profiles}
      />
    </Section>
  );
}
