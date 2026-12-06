import { useContext } from 'preact/hooks';
import { useLocation } from 'preact-iso';
import { msg, plural } from '@lingui/core/macro';
import { useLingui } from '@lingui/react/macro';
import { ApiServiceContext } from '../../../services/ApiService.js';
import { Field, Input } from '../../../ui/Field.jsx';
import { TextLink } from '../../../ui/Controls.jsx';
import { Links, Section } from '../../../ui/settings/parts.jsx';

const formatTimestamp = (timestamp, never) =>
  timestamp ? new Date(timestamp * 1000).toLocaleString() : never;

const TASKS = [
  {
    key: 'backflush',
    title: msg`Backflush`,
    start: msg`Start a backflush`,
    timeField: 'backflushIntervalDays',
    timeUnit: msg`days`,
    timeDefault: 14,
    shotsField: 'backflushIntervalShots',
    lastTimeField: 'lastBackflushTime',
    shotsSinceField: 'shotsSinceBackflush',
  },
  {
    key: 'descaling',
    title: msg`Descaling`,
    start: msg`Start descaling`,
    timeField: 'descalingIntervalWeeks',
    timeUnit: msg`weeks`,
    timeDefault: 6,
    shotsField: 'descalingIntervalShots',
    lastTimeField: 'lastDescalingTime',
    shotsSinceField: 'shotsSinceDescaling',
  },
];

function CleaningTask({ task, form, set, onStart, onComplete }) {
  const { t, i18n } = useLingui();
  const shotsSince = Number(form[task.shotsSinceField] ?? 0);
  const lastTime = formatTimestamp(form[task.lastTimeField], t`never`);
  const since = plural(shotsSince, { one: '# shot since', other: '# shots since' });
  const title = i18n._(task.title);
  return (
    <div>
      <Field label={title} help={t`Last done ${lastTime}, ${since}`}>
        {(id, helpId) => (
          <>
            <Input
              id={id}
              name={task.timeField}
              aria-describedby={helpId}
              aria-label={t`${title}, every`}
              type='number'
              inputMode='numeric'
              min='0'
              width={120}
              unit={i18n._(task.timeUnit)}
              value={form[task.timeField] ?? task.timeDefault}
              onInput={e => set(task.timeField, e.currentTarget.value)}
            />
            <Input
              name={task.shotsField}
              aria-label={t`${title}, or every`}
              type='number'
              inputMode='numeric'
              min='0'
              width={120}
              unit={t`shots`}
              value={form[task.shotsField] ?? 0}
              onInput={e => set(task.shotsField, e.currentTarget.value)}
            />
          </>
        )}
      </Field>
      <Links className='pb-3'>
        <TextLink onClick={onStart}>{i18n._(task.start)}</TextLink>
        <TextLink onClick={onComplete}>{t`Mark as done`}</TextLink>
      </Links>
    </div>
  );
}

// `commit` records values the machine already saved, so they do not count as unsaved edits.
export function CleaningSection({ form, set, commit }) {
  const apiService = useContext(ApiServiceContext);
  const { route } = useLocation();
  const { t } = useLingui();

  const start = task => {
    apiService.send({ tp: `req:cleaning:${task.key}:start` });
    route('/');
  };

  const complete = task => {
    apiService.send({ tp: `req:cleaning:${task.key}:complete` });
    commit(task.lastTimeField, Math.floor(Date.now() / 1000));
    commit(task.shotsSinceField, 0);
  };

  return (
    <Section
      title={t`Cleaning and maintenance`}
      help={t`A cleaning warning shows once either interval is reached. Set an interval to 0 to turn it off. Running the cleaning profile to the end marks it as done.`}
    >
      {TASKS.map(task => (
        <CleaningTask
          key={task.key}
          task={task}
          form={form}
          set={set}
          onStart={() => start(task)}
          onComplete={() => complete(task)}
        />
      ))}
    </Section>
  );
}
