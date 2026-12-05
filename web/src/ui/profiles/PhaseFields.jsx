import { Trans, useLingui } from '@lingui/react/macro';
import { Choice } from '../Tabs.jsx';
import { Field, Input, Select, Toggle } from '../Field.jsx';
import { TextLink } from '../Controls.jsx';
import { FigureStepper } from './FigureEdit.jsx';
import {
  RAMP_STYLES,
  TARGET_TYPES,
  decimalsFor,
  num,
  profileTimeline,
  pumpMode,
  pumpPower,
  rampType,
  targetTypeOf,
} from './profileModel.js';

const isObject = v => v !== null && typeof v === 'object';

function PhaseKind({ phase, onField }) {
  const { t } = useLingui();
  return (
    <Field label={t`Kind`} help={t`Pre-infusion phases come before the brew`}>
      <Choice
        ariaLabel={t`Kind of phase`}
        items={[
          { value: 'preinfusion', label: t`Pre-infusion` },
          { value: 'brew', label: t({ message: 'Brew', context: 'phase type' }) },
        ]}
        value={phase.phase}
        onChange={v => onField('phase', v)}
        className='gap-[22px]'
      />
    </Field>
  );
}

function PhaseName({ phase, onField }) {
  const { t } = useLingui();
  return (
    <Field label={t`Name`}>
      {id => (
        <Input
          id={id}
          width={180}
          placeholder={t`Name...`}
          value={phase.name ?? ''}
          onInput={e => onField('name', e.currentTarget.value)}
        />
      )}
    </Field>
  );
}

function Valve({ phase, onField }) {
  const { t } = useLingui();
  return (
    <Field label={t`Valve`} help={t`Closed keeps the pressure in the puck`}>
      <Choice
        ariaLabel={t`Valve state selection`}
        items={[
          { value: 1, label: t({ message: 'Open', context: 'valve state' }) },
          { value: 0, label: t({ message: 'Closed', context: 'valve state' }) },
        ]}
        value={phase.valve ? 1 : 0}
        onChange={v => onField('valve', v)}
        className='gap-[22px]'
      />
    </Field>
  );
}

/** Pump mode words. Pressure and flow need a pressure sensor (legacy rule). */
function PumpChoice({ phase, onField, pressureAvailable, pro }) {
  const { t } = useLingui();
  const mode = pumpMode(phase);
  const kind = mode.replace('hold-', '');
  const pump = isObject(phase.pump) ? phase.pump : {};
  const items = [
    { value: 'off', label: t({ message: 'Off', context: 'pump mode' }) },
    { value: 'power', label: t({ message: 'Power', context: 'pump mode' }) },
  ];
  if (pressureAvailable || kind === 'pressure' || kind === 'flow') {
    items.push(
      { value: 'pressure', label: t({ message: 'Pressure', context: 'pump mode' }) },
      { value: 'flow', label: t({ message: 'Flow', context: 'pump mode' }) },
    );
  }
  const change = next => {
    if (next === kind) return;
    if (next === 'off') onField('pump', 0);
    else if (next === 'power') onField('pump', 100);
    else
      onField('pump', {
        target: next,
        pressure: Math.max(num(pump.pressure, 0), 0),
        flow: Math.max(num(pump.flow, 0), 0),
      });
  };
  return (
    <Field
      layout='stack'
      label={t`Pump`}
      help={
        pro
          ? t`Hold a power, a pressure or a flow`
          : t`Run the pump at a power, a pressure or a flow`
      }
    >
      <Choice
        ariaLabel={t`Pump mode selection`}
        items={items}
        value={kind}
        onChange={change}
        className='flex-wrap gap-x-[22px]'
      />
    </Field>
  );
}

/** Pump targets and limits for the current mode, with the legacy labels' meaning. */
function PumpValues({ phase, index, phases, onField, pro }) {
  const { t } = useLingui();
  const mode = pumpMode(phase);
  const pump = isObject(phase.pump) ? phase.pump : {};
  const setPump = (key, value) => onField('pump', { ...pump, [key]: value });

  if (mode === 'off') return null;
  if (mode === 'power') {
    return (
      <Field label={t`Pump power`} help={t`Share of the pump's full power`}>
        {id => (
          <FigureStepper
            id={id}
            value={pumpPower(phase)}
            unit='%'
            step={5}
            min={0}
            max={100}
            label={t`Pump power`}
            onChange={v => onField('pump', Math.round(v))}
          />
        )}
      </Field>
    );
  }

  const held = mode === 'hold-pressure' || mode === 'hold-flow';
  const kind = mode.replace('hold-', '');
  const holdKey = kind;
  // The value a held phase keeps, so turning "keep" off starts from what the curve shows.
  const heldValue = () => {
    const item = profileTimeline(phases).phases[index];
    return Math.round((item?.target ?? 0) * 10) / 10;
  };

  const pressureField = (
    <Field
      key='pressure'
      label={kind === 'pressure' ? t`Target` : t`Maximum pressure`}
      help={kind === 'pressure' ? t`Pressure to hold` : t`0 means no limit`}
    >
      {id => (
        <FigureStepper
          id={id}
          value={num(pump.pressure, 0)}
          unit='bar'
          step={0.1}
          min={kind === 'pressure' ? 0.1 : 0}
          max={20}
          decimals={decimalsFor(num(pump.pressure, 0), 1)}
          label={kind === 'pressure' ? t`Target pressure` : t`Maximum pressure`}
          onChange={v => setPump('pressure', v)}
        />
      )}
    </Field>
  );
  const flowField = (
    <Field
      key='flow'
      label={kind === 'flow' ? t`Target` : t`Maximum flow`}
      help={kind === 'flow' ? t`Flow to hold` : t`0 means no limit`}
    >
      {id => (
        <FigureStepper
          id={id}
          value={num(pump.flow, 0)}
          unit='ml/s'
          step={0.1}
          min={kind === 'flow' ? 0.1 : 0}
          max={20}
          decimals={decimalsFor(num(pump.flow, 0), 1)}
          label={kind === 'flow' ? t`Target flow` : t`Maximum flow`}
          onChange={v => setPump('flow', v)}
        />
      )}
    </Field>
  );

  return (
    <>
      {pro && (
        <Field
          label={kind === 'pressure' ? t`Keep the pressure` : t`Keep the flow`}
          help={t`Hold whatever the previous phase reached`}
        >
          {id => (
            <Toggle
              id={id}
              checked={held}
              onChange={on => setPump(holdKey, on ? -1 : heldValue())}
            />
          )}
        </Field>
      )}
      {kind === 'pressure' ? (
        <>
          {!held && pressureField}
          {flowField}
        </>
      ) : (
        <>
          {!held && flowField}
          {pressureField}
        </>
      )}
    </>
  );
}

function Duration({ phase, onField, pro }) {
  const { t } = useLingui();
  const value = num(phase.duration, 0);
  return (
    <Field
      label={t`Duration`}
      help={pro ? t`Or earlier, when a stop condition is met` : t`Or earlier, at the weight below`}
    >
      {id => (
        <FigureStepper
          id={id}
          value={value}
          unit='s'
          step={1}
          min={0}
          max={600}
          decimals={decimalsFor(value)}
          label={t`Duration`}
          onChange={v => onField('duration', v)}
        />
      )}
    </Field>
  );
}

function Ramp({ phase, onField }) {
  const { t, i18n } = useLingui();
  const transition = phase.transition || {};
  const type = rampType(phase);
  const setTransition = patch => onField('transition', { ...transition, ...patch });
  const target = transition.target || 'time';
  const rampUnit = target === 'volumetric' ? 'g' : target === 'pumped' ? 'ml' : 's';
  return (
    <>
      <Field label={t`Ramp`} help={t`How the target is reached`}>
        {id => (
          <Select
            id={id}
            width={190}
            value={type}
            options={RAMP_STYLES.map(s => ({ value: s.value, label: i18n._(s.label) }))}
            onChange={e => {
              const next = e.currentTarget.value;
              setTransition(next === 'instant' ? { type: next, duration: 0 } : { type: next });
            }}
          />
        )}
      </Field>
      {type !== 'instant' && (
        <>
          <Field label={t`Ramp length`}>
            {id => (
              <FigureStepper
                id={id}
                value={num(transition.duration, 0)}
                unit={rampUnit}
                step={0.5}
                min={0}
                decimals={decimalsFor(num(transition.duration, 0))}
                label={t`Ramp length`}
                onChange={v => setTransition({ duration: v })}
              />
            )}
          </Field>
          <Field layout='stack' label={t`Ramp measured by`}>
            <Choice
              ariaLabel={t`Ramp target selection`}
              items={[
                { value: 'time', label: t({ message: 'Time', context: 'ramp target' }) },
                { value: 'volumetric', label: t`Weight in phase` },
                { value: 'pumped', label: t`Water pumped` },
              ]}
              value={target}
              onChange={v => setTransition({ target: v })}
              className='flex-wrap gap-x-[22px]'
            />
          </Field>
          <Field layout='stack' label={t`Start the ramp from`}>
            <Choice
              ariaLabel={t`Start the ramp from`}
              items={[
                { value: false, label: t`Previous target` },
                { value: true, label: t`Current value` },
              ]}
              value={!!transition.adaptive}
              onChange={v => setTransition({ adaptive: v })}
              className='flex-wrap gap-x-[22px]'
            />
          </Field>
        </>
      )}
    </>
  );
}

function Temperature({ phase, onField }) {
  const { t } = useLingui();
  const value = num(phase.temperature, 0);
  return (
    <Field label={t`Temperature`} help={t`0 uses the profile temperature`}>
      {id => (
        <FigureStepper
          id={id}
          value={value}
          unit='°C'
          step={0.5}
          min={0}
          max={150}
          decimals={decimalsFor(value, 1)}
          label={t`Phase temperature`}
          onChange={v => onField('temperature', v)}
        />
      )}
    </Field>
  );
}

/** Stop conditions of a pro phase: one row per target, "whichever comes first". */
function StopConditions({ phase, onField }) {
  const { t, i18n } = useLingui();
  const targets = phase.targets || [];
  const available = TARGET_TYPES.filter(
    tt => !targets.find(tg => tg.type === tt.type && (tg.operator || 'gte') === tt.operator),
  );
  const setTargets = next => onField('targets', next);
  return (
    <div className='pt-[14px]'>
      <div className='am-field__label'>
        <Trans>Stop when</Trans>
      </div>
      <div className='am-field__help'>
        {targets.length > 1 ? (
          <Trans>Whichever comes first</Trans>
        ) : targets.length === 1 ? (
          <Trans>Or when the duration runs out</Trans>
        ) : (
          <Trans>Only when the duration runs out</Trans>
        )}
      </div>
      {targets.map((target, i) => {
        const tt = targetTypeOf(target);
        const name = i18n._(tt.label);
        const value = num(target.value, 0);
        return (
          <div
            key={`${target.type}-${target.operator || 'gte'}`}
            className='flex flex-wrap items-center justify-between gap-x-6 gap-y-2 py-2'
          >
            <span className='text-label text-roast'>{name}</span>
            <span className='ml-auto flex items-center gap-5'>
              <FigureStepper
                value={value}
                unit={tt.unitPosition === 'left' ? undefined : tt.unit}
                unitLeft={tt.unitPosition === 'left' ? tt.unit : undefined}
                step={0.1}
                min={0}
                decimals={decimalsFor(value, 1)}
                label={name}
                onChange={v =>
                  setTargets(targets.map((tg, k) => (k === i ? { ...tg, value: v } : tg)))
                }
              />
              <TextLink
                tone='rust'
                aria-label={t`Remove target`}
                onClick={() => setTargets(targets.filter((_, k) => k !== i))}
              >
                <Trans>Remove</Trans>
              </TextLink>
            </span>
          </div>
        );
      })}
      {available.length > 0 ? (
        <div className='pt-2'>
          <Select
            width={240}
            aria-label={t`Add stop condition`}
            value=''
            onChange={e => {
              const key = e.currentTarget.value;
              const tt = TARGET_TYPES.find(x => `${x.type}-${x.operator}` === key);
              e.currentTarget.value = '';
              if (tt) setTargets([...targets, { type: tt.type, operator: tt.operator, value: 0 }]);
            }}
          >
            <option value='' disabled>
              {t`Add stop condition`}
            </option>
            {available.map(tt => (
              <option key={`${tt.type}-${tt.operator}`} value={`${tt.type}-${tt.operator}`}>
                {i18n._(tt.label)}
              </option>
            ))}
          </Select>
        </div>
      ) : (
        <p className='text-caption text-roast pt-2 font-medium'>
          <Trans>No more types available</Trans>
        </p>
      )}
    </div>
  );
}

/** Simple profiles stop on one weight (0 = no weight stop), as in the legacy simple editor. */
function SimpleWeight({ phase, onChange }) {
  const { t } = useLingui();
  const target = (phase.targets || []).find(tg => tg.type === 'volumetric');
  const value = num(target?.value, 0);
  return (
    <Field label={t`Stop at weight`} help={t`0 stops by time only`}>
      {id => (
        <FigureStepper
          id={id}
          value={value}
          unit='g'
          step={0.5}
          min={0}
          max={200}
          decimals={decimalsFor(value)}
          label={t`Target weight in grams`}
          onChange={v =>
            onChange({
              ...phase,
              targets: Number.isFinite(v) && v > 0 ? [{ type: 'volumetric', value: v }] : [],
            })
          }
        />
      )}
    </Field>
  );
}

/**
 * Every field of one phase, in two columns of rows when the pane is wide enough (spec 5.4).
 * Pro phases: pump (with hold), target and limit, valve, duration, ramp, temperature and stop
 * conditions. Simple phases: pump, power or target and limit, valve, duration and a weight stop.
 *
 * @param {object} props
 * @param {object} props.phase
 * @param {number} props.index
 * @param {object[]} props.phases all phases (for held values)
 * @param {boolean} props.pro
 * @param {boolean} props.pressureAvailable
 * @param {(phase: object) => void} props.onChange
 * @param {() => void} props.onRemove
 */
export function PhaseFields({ phase, index, phases, pro, pressureAvailable, onChange, onRemove }) {
  const { t } = useLingui();
  const onField = (field, value) => onChange({ ...phase, [field]: value });
  const number = index + 1;
  return (
    <section className='pf-phase' role='group' aria-label={t`Phase ${number} configuration`}>
      <div className='grid grid-cols-1 gap-x-10 @min-[700px]:grid-cols-2'>
        <div>
          <PhaseName phase={phase} onField={onField} />
          <PumpChoice
            phase={phase}
            onField={onField}
            pressureAvailable={pressureAvailable}
            pro={pro}
          />
          <PumpValues phase={phase} index={index} phases={phases} onField={onField} pro={pro} />
          <Valve phase={phase} onField={onField} />
        </div>
        <div>
          <PhaseKind phase={phase} onField={onField} />
          <Duration phase={phase} onField={onField} pro={pro} />
          {pro ? (
            <>
              <Ramp phase={phase} onField={onField} />
              <Temperature phase={phase} onField={onField} />
              <StopConditions phase={phase} onField={onField} />
            </>
          ) : (
            <SimpleWeight phase={phase} onChange={onChange} />
          )}
        </div>
      </div>
      <div className='pt-6'>
        <TextLink tone='rust' onClick={onRemove} aria-label={t`Delete phase ${number}`}>
          <Trans>Remove this phase</Trans>
        </TextLink>
      </div>
    </section>
  );
}
