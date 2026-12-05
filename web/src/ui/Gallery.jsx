// Dev-only gallery of the src/ui primitives (route /_ui, only registered when import.meta.env.DEV).
// Strings here are fixtures, not product copy, so they are deliberately not translated.
import { useRef, useState } from 'preact/hooks';
import {
  ActionCircle,
  Choice,
  Dialog,
  EmptyState,
  ErrorState,
  Field,
  InlineNotice,
  Input,
  Instrument,
  ListRow,
  Loading,
  Numeral,
  PageTitle,
  Pair,
  Pill,
  Popover,
  Ruler,
  Select,
  Sheet,
  SideArc,
  Sparkline,
  Stepper,
  Tabs,
  TextArea,
  TextLink,
  Toggle,
  useIsDesktop,
} from './index.js';
import { RecorderChart, RecorderLegend } from './RecorderChart.jsx';

// The synthetic "Classic 9 bar" shot of the mockups (docs/design/final/html/build.py).
function shot(tmax = 28) {
  const out = [];
  for (let k = 0; k <= tmax * 10; k += 2) {
    const t = k / 10;
    let p;
    if (t < 2) p = (2.5 * t) / 2;
    else if (t < 8) p = 2.5;
    else if (t < 11) p = 2.5 + (6.6 * (t - 8)) / 3;
    else p = 9.1 - (1.2 * (t - 11)) / 17;
    p += 0.08 * Math.sin(t * 2.3) * (t > 11 ? 1 : 0);
    const w = t < 9 ? 0 : 36.4 * ((t - 9) / 19) ** 1.12;
    const fl = t < 8.5 ? 0 : Math.min(2.4, 0.6 + 1.9 * (1 - Math.exp(-(t - 8.5) / 2.5)));
    const tt = 93 - 0.7 * Math.exp(-(((t - 10) / 3) ** 2)) + 0.05 * Math.sin(t);
    out.push({ t, pressure: p, weight: w, flow: fl, temperature: tt });
  }
  return out;
}

const CLASSIC = [0, 2.5, 2.5, 2.5, 9, 8.9, 8.7, 8.5, 8.3, 8.1, 8];
const PHASES = [
  { t: 0, name: 'Pre-infusion' },
  { t: 8, name: 'Extraction' },
];

function Section({ title, children }) {
  return (
    <section className='mt-16'>
      <h2 className='text-h2 mb-6'>{title}</h2>
      {children}
    </section>
  );
}

export function Gallery() {
  const desk = useIsDesktop();
  const [mode, setMode] = useState('brew');
  const [pump, setPump] = useState('pressure');
  const [target, setTarget] = useState(9);
  const [on, setOn] = useState(true);
  const [dialog, setDialog] = useState(false);
  const [sheet, setSheet] = useState(false);
  const [pop, setPop] = useState(false);
  const [show, setShow] = useState({
    pressure: true,
    weight: true,
    temperature: true,
    flow: false,
  });
  const anchor = useRef(null);
  const samples = shot(24);

  return (
    <div className='max-w-[1312px]'>
      <PageTitle
        title='Primitives'
        actions={
          <>
            <TextLink href='/'>Machine</TextLink>
            <TextLink tone='rust' onClick={() => setDialog(true)}>
              Delete
            </TextLink>
          </>
        }
      />

      <Section title='Instrument'>
        <div className='flex flex-wrap items-start gap-16'>
          <Instrument
            radius={desk ? 300 : 166}
            left={{ value: 92.6, setpoint: 93 }}
            right={{ value: 8.7, setpoint: 9 }}
            leftValue={
              <Numeral
                value={92.6}
                decimals={1}
                unit='°C'
                className={desk ? 'text-arc' : 'text-arc-sm'}
              />
            }
            rightValue={
              <Numeral
                value={8.7}
                decimals={1}
                unit='bar'
                className={desk ? 'text-arc' : 'text-arc-sm'}
              />
            }
            contentClassName={desk ? 'pt-6' : 'pt-4'}
          >
            <Tabs
              items={[
                { value: 'brew', label: 'Brew' },
                { value: 'steam', label: 'Steam' },
                { value: 'water', label: 'Water' },
                { value: 'flush', label: 'Flush' },
              ]}
              value={mode}
              onChange={setMode}
              className={desk ? 'gap-[34px]' : 'gap-7'}
            />
            <div className={`font-display mt-6 ${desk ? 'text-[30px]' : 'text-[23px]'}`}>
              Classic 9 bar
            </div>
            <div className='text-label text-roast mt-2'>Extraction, 9 bar</div>
            <Pair
              className={`mt-6 ${desk ? 'text-hero' : 'text-pair-sm'}`}
              items={[
                { value: 24, unit: 's' },
                { value: 31.2, unit: 'g', decimals: 1 },
              ]}
            />
            <Ruler
              className='mt-8'
              value={31.2 / 36}
              width={desk ? 300 : 200}
              phase={0.1}
              label={<Numeral value={36} unit='g' className='text-figure' />}
            />
            <div className='mt-6'>
              <ActionCircle glyph='stop' size={desk ? 80 : 64} label='Stop' />
            </div>
          </Instrument>
          <div className='flex gap-10'>
            <SideArc side='left' radius={140} value={78} setpoint={93} />
            <SideArc side='right' radius={140} state='idle' />
            <SideArc side='left' radius={140} state='error' />
          </div>
        </div>
      </Section>

      <Section title='Numerals'>
        <div className='flex flex-wrap items-baseline gap-10'>
          <Pair
            className='text-hero'
            items={[
              { value: 32, unit: 's' },
              { value: 36, unit: 'g' },
            ]}
          />
          <Numeral value={36} unit='g' className='text-hero-sm' />
          <Pair
            separator={false}
            className='text-figure'
            items={[
              { value: 28, unit: 's' },
              { value: 36.4, unit: 'g', decimals: 1 },
            ]}
          />
          <Numeral value={null} unit='g' className='text-figure text-roast' />
        </div>
      </Section>

      <Section title='Controls'>
        <div className='flex flex-wrap items-start gap-10'>
          <ActionCircle glyph='play' ariaLabel='Start' />
          <ActionCircle glyph='flush' kind='secondary' label='Flush' />
          <ActionCircle glyph='adjust' kind='secondary' label='Adjust' />
          <ActionCircle glyph='saveNew' kind='secondary' label='Save as new' disabled />
          <ActionCircle glyph='power' kind='quiet' size={44} ariaLabel='Standby' />
          <ActionCircle glyph='check' size={64} label='Done' />
        </div>
        <div className='mt-10 flex flex-wrap items-center gap-6'>
          <Pill>Save</Pill>
          <TextLink>Save as new</TextLink>
          <span className='text-caption text-roast font-medium'>Unsaved changes</span>
          <TextLink tone='rust'>Delete</TextLink>
          <Pill disabled>Disabled</Pill>
        </div>
      </Section>

      <Section title='Words'>
        <Tabs
          variant='nav'
          value='history'
          className='gap-7'
          items={[
            { value: 'history', href: '/_ui', label: 'History' },
            { value: 'analyzer', href: '/_ui', label: 'Analyzer' },
            { value: 'statistics', href: '/_ui', label: 'Statistics' },
          ]}
        />
      </Section>

      <Section title='Rows'>
        <div className='max-w-[400px] pl-5'>
          <div className='text-caption text-roast'>Favourites</div>
          {[
            ['Classic 9 bar', 93, 36, 30, true],
            ['Turbo shot', 92, 45, 15, false],
            ['Londinium lever, long soak and a slow decline', 93, 36, 35, false],
          ].map(([name, temp, out, time, sel]) => (
            <ListRow
              key={name}
              href='/_ui'
              selected={sel}
              trailing={<Sparkline points={CLASSIC} max={10} />}
            >
              <span className='font-display text-ink block truncate text-[22px] leading-[1.2]'>
                {name}
              </span>
              <Pair
                separator={false}
                className='text-figure-sm text-roast mt-1'
                items={[
                  { value: temp, unit: '°C' },
                  { value: out, unit: 'g' },
                  { value: time, unit: 's' },
                ]}
              />
            </ListRow>
          ))}
        </div>
      </Section>

      <Section title='Fields'>
        <div className='max-w-text'>
          <Field label='Brightness' help='Main and standby'>
            {id => (
              <div className='flex gap-3'>
                <Input id={id} width={84} defaultValue='16' inputMode='numeric' />
                <Input width={84} defaultValue='2' inputMode='numeric' aria-label='Standby' />
              </div>
            )}
          </Field>
          <Field label='Standby after' help='No activity on the machine'>
            {id => <Input id={id} unit='min' defaultValue='15' inputMode='numeric' />}
          </Field>
          <Field label='While brewing, show'>
            <Choice
              items={[
                { value: 'progress', label: 'Progress' },
                { value: 'chart', label: 'Chart' },
              ]}
              value='progress'
              className='gap-[22px]'
            />
          </Field>
          <Field label='Startup profile'>
            {id => (
              <Select
                id={id}
                width={240}
                options={[
                  { value: 'a', label: 'Classic 9 bar' },
                  { value: 'b', label: 'Turbo shot' },
                ]}
              />
            )}
          </Field>
          <Field label='Pump' help='Hold a pressure, or a flow'>
            <Choice
              items={[
                { value: 'pressure', label: 'Pressure' },
                { value: 'flow', label: 'Flow' },
              ]}
              value={pump}
              onChange={setPump}
              className='gap-[22px]'
            />
          </Field>
          <Field label='Target'>
            <Stepper
              value={target}
              unit='bar'
              step={0.5}
              min={0}
              max={12}
              decimals={1}
              onChange={setTarget}
              decrementLabel='Lower the target'
              incrementLabel='Raise the target'
            />
          </Field>
          <Field label='Home Assistant' help='Publish the machine over MQTT'>
            {id => <Toggle id={id} checked={on} onChange={setOn} />}
          </Field>
          <Field label='Notes' layout='stack'>
            {id => <TextArea id={id} placeholder='A touch sour. Grind one step finer.' />}
          </Field>
          <Field label='Hostname' error='Use letters, digits and hyphens only'>
            {id => <Input id={id} width={240} defaultValue='anita mate' invalid />}
          </Field>
        </div>
      </Section>

      <Section title='Chart'>
        <div className='max-w-[500px]'>
          <div className='flex items-baseline justify-between'>
            <h2 className='text-h2'>This shot</h2>
            <span className='text-caption text-roast'>Classic 9 bar, from 18.0 g</span>
          </div>
          <RecorderChart
            className='mt-6'
            samples={samples}
            phases={PHASES}
            show={show}
            duration={36}
            live
          />
          <RecorderLegend
            className='mt-1'
            show={show}
            flow
            onToggle={k => setShow(s => ({ ...s, [k]: !s[k] }))}
          />
        </div>
        <div className='mt-10 max-w-[342px]'>
          <RecorderChart samples={shot(28)} phases={PHASES} size='compact' />
        </div>
      </Section>

      <Section title='Overlays'>
        <div className='flex flex-wrap items-center gap-6'>
          <TextLink onClick={() => setDialog(true)}>Open dialog</TextLink>
          <TextLink onClick={() => setSheet(true)}>Open sheet</TextLink>
          <button
            ref={anchor}
            type='button'
            className='font-display inline-flex items-center gap-1 text-[30px]'
            aria-expanded={pop}
            onClick={() => setPop(p => !p)}
          >
            Classic 9 bar
          </button>
        </div>
        <Popover open={pop} onClose={() => setPop(false)} anchor={anchor} ariaLabel='Favourites'>
          {['Classic 9 bar', 'Turbo shot', 'Blooming espresso'].map((n, i) => (
            <ListRow key={n} onClick={() => setPop(false)} selected={i === 0}>
              <span className='font-display text-h3'>{n}</span>
            </ListRow>
          ))}
        </Popover>
        <Dialog open={dialog} onClose={() => setDialog(false)} title='Brew anyway?'>
          <InlineNotice tone='error'>The water tank is low</InlineNotice>
          <InlineNotice className='mt-3'>The scale is not connected</InlineNotice>
          <div className='mt-8 flex items-center gap-6'>
            <Pill onClick={() => setDialog(false)}>Brew anyway</Pill>
            <TextLink onClick={() => setDialog(false)}>Back</TextLink>
          </div>
        </Dialog>
        <Sheet open={sheet} onClose={() => setSheet(false)} title='Favourites'>
          {['Classic 9 bar', 'Turbo shot'].map(n => (
            <ListRow key={n} onClick={() => setSheet(false)}>
              <span className='font-display text-[22px]'>{n}</span>
            </ListRow>
          ))}
          <TextLink href='/profiles' className='mt-3'>
            All profiles
          </TextLink>
        </Sheet>
      </Section>

      <Section title='States'>
        <div className='desk:grid-cols-3 grid gap-10'>
          <EmptyState title='No shots yet' action={<TextLink href='/'>Pull one</TextLink>}>
            Shots appear here as soon as one finishes.
          </EmptyState>
          <ErrorState
            title='The history could not be loaded'
            action={<TextLink>Try again</TextLink>}
          >
            The machine did not answer. Check that it is on and on the same Wi-Fi.
          </ErrorState>
          <Loading />
        </div>
      </Section>
    </div>
  );
}
