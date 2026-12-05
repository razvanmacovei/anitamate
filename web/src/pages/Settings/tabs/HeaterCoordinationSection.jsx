import { Trans, useLingui } from '@lingui/react/macro';
import { machine } from '../../../services/ApiService.js';
import { Field, Toggle } from '../../../ui/Field.jsx';
import { InlineNotice } from '../../../ui/States.jsx';

export function HeaterCoordinationSection({ form, set }) {
  const { t } = useLingui();
  if (!machine.value.capabilities.dualBoiler) return null;
  return (
    <>
      <Field
        label={t`Heater coordination`}
        help={t`Powers the heaters one at a time instead of together, brew boiler first.`}
      >
        {(id, helpId) => (
          <Toggle
            id={id}
            aria-describedby={helpId}
            checked={!!form.heaterCoordinationEnabled}
            onChange={value => set('heaterCoordinationEnabled', value)}
          />
        )}
      </Field>
      <InlineNotice tone='warning' className='pb-2'>
        <Trans>
          On 120 V machines keep heater coordination on. Running both heaters together can overload
          the circuit, blow a fuse or trip a breaker, and create a fire hazard. Turn it off only if
          the machine and its circuit are rated to power both heaters at once.
        </Trans>
      </InlineNotice>
    </>
  );
}
