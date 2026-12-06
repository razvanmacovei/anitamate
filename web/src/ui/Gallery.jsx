// Dev-only gallery of the src/ui primitives (route /_ui, only registered when import.meta.env.DEV).
// Strings here are fixtures, not product copy, so they are deliberately not translated.
import { useEffect, useRef, useState } from 'preact/hooks';
import {
  Bloom,
  BloomMark,
  Capsule,
  Choice,
  Dialog,
  Disc,
  EmptyState,
  ErrorState,
  Field,
  GLYPH_NAMES,
  Glyph,
  GlyphButton,
  InlineNotice,
  Input,
  ListRow,
  Loading,
  Numeral,
  Pair,
  Popover,
  Ruler,
  Select,
  Sheet,
  SideArc,
  Sparkline,
  Stage,
  StageDisc,
  StageSides,
  StageText,
  Stepper,
  Tabs,
  TextArea,
  TextLink,
  Toggle,
  BLOOM,
} from './index.js';
import { RecorderChart, RecorderLegend } from './RecorderChart.jsx';

// The synthetic "Classic 9 bar" shot of the mockups.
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
  { t: 0, name: 'Preinfusion' },
  { t: 8, name: 'Extraction' },
];

const PALETTE = [
  ['copper', 'bg-copper'],
  ['ground', 'bg-ground'],
  ['rim', 'bg-rim'],
  ['deep', 'bg-deep'],
  ['cream', 'bg-cream'],
  ['latte', 'bg-latte'],
  ['honey', 'bg-honey'],
  ['sage', 'bg-sage'],
  ['coral', 'bg-coral'],
  ['glass', 'bg-glass'],
  ['glass-soft', 'bg-glass-soft'],
  ['hair', 'bg-hair'],
  ['line', 'bg-line'],
  ['faint', 'bg-faint'],
];

function Section({ title, children }) {
  return (
    <section className='border-hair border-t py-12'>
      <h2 className='text-section font-display text-cream mb-8 text-center'>{title}</h2>
      <div className='flex flex-col items-center gap-8'>{children}</div>
    </section>
  );
}

// The Bloom in every state, on a real Stage, with a fake shot driving it.
function BloomDemo() {
  const [state, setState] = useState('rest');
  const [grams, setGrams] = useState(0);
  const [temp, setTemp] = useState(60);
  const [ready, setReady] = useState(0);
  const hero = useRef(null);
  const pair = useRef(null);

  useEffect(() => {
    if (state !== 'shot' && state !== 'heat') return undefined;
    const timer = setInterval(() => {
      if (state === 'shot') setGrams(g => (g >= 36 ? 36 : Math.round((g + 0.4) * 10) / 10));
      else setTemp(v => (v >= 93 ? 93 : v + 1));
    }, 250);
    return () => clearInterval(timer);
  }, [state]);

  const heatP = BLOOM.P_REST * Math.pow(Math.max(0, Math.min(1, (temp - 20) / 73)), 1 / 0.7);
  const p =
    state === 'shot' || state === 'done' ? grams / 36 : state === 'heat' ? heatP : undefined;
  const brewing = state === 'shot' || state === 'done';
  const pick = next => {
    if (next === 'shot') setGrams(0);
    if (next === 'heat') setTemp(60);
    setState(next);
  };

  return (
    <>
      <Tabs
        ariaLabel='Bloom state'
        value={state}
        onChange={pick}
        items={['rest', 'heat', 'cool', 'shot', 'done', 'off'].map(v => ({ value: v, label: v }))}
      />
      <Stage
        arcs={{
          left: {
            value: brewing ? 92 : temp,
            setpoint: 93,
            min: 20,
            max: 140,
            moving: state === 'heat' && temp < 93,
          },
          right: { value: state === 'shot' ? 9 : 0 },
        }}
        bloom={<Bloom state={state} p={p} swellKey={ready} holes={brewing ? [pair] : [hero]} />}
      >
        <StageText y={80} className='text-latte'>
          {state === 'shot' ? 'Extraction' : state === 'done' ? 'Done' : ' '}
        </StageText>
        <StageText y={152} size={22} className='text-cream'>
          Classic 9 bar
        </StageText>
        {brewing ? (
          <StageText y={328} font='display' size={64}>
            <span ref={pair}>
              <Pair
                items={[
                  { value: Math.round(grams * 0.8), unit: 's', className: 'text-sage' },
                  { value: grams, decimals: 1, unit: 'g' },
                ]}
              />
            </span>
          </StageText>
        ) : (
          <>
            <StageText y={272} font='display' size={120} min={84}>
              <span ref={hero}>
                <Numeral value={state === 'heat' ? temp : 93} deg dim={state === 'heat'} />
              </span>
            </StageText>
            <StageText y={316} className='text-latte'>
              36 g
            </StageText>
          </>
        )}
        {!brewing && (
          <StageSides
            opacity={0.35}
            left={{ glyph: 'chevL', label: 'Previous profile' }}
            right={{ glyph: 'chevR', label: 'Next profile' }}
          />
        )}
        <StageDisc>
          {state === 'shot' ? (
            <Disc kind='stop' label='Stop' onClick={() => setState('done')} />
          ) : state === 'heat' ? (
            <Disc kind='glass' label='Heating' hint='Ready at 93°' />
          ) : state === 'off' ? (
            <Disc kind='glass' glyph='power' label='Turn on' onClick={() => setState('rest')} />
          ) : (
            <Disc glyph='play' label='Start' hint='Start' onClick={() => pick('shot')} />
          )}
        </StageDisc>
      </Stage>
      <div className='flex gap-7'>
        <TextLink onClick={() => setReady(r => r + 1)}>Play the ready swell</TextLink>
        <TextLink onClick={() => setGrams(g => Math.min(36, g + 6))}>Add 6 g</TextLink>
      </div>
    </>
  );
}

export function Gallery() {
  const [tab, setTab] = useState('brew');
  const [choice, setChoice] = useState('pressure');
  const [on, setOn] = useState(true);
  const [dose, setDose] = useState(18);
  const [dialog, setDialog] = useState(false);
  const [sheet, setSheet] = useState(false);
  const [pop, setPop] = useState(false);
  const [show, setShow] = useState({ pressure: true, weight: true, temperature: true });
  const anchor = useRef(null);
  const samples = shot();

  return (
    <div className='text-cream pb-24'>
      <header className='flex flex-col items-center gap-4 pb-12 text-center'>
        <BloomMark size={96} />
        <h1 className='text-title font-display m-0'>v3 primitives</h1>
        <p className='text-latte m-0'>Every piece of src/ui on the rust ground.</p>
      </header>

      <Section title='Palette'>
        <div className='grid grid-cols-7 gap-4'>
          {PALETTE.map(([name, cls]) => (
            <div key={name} className='flex flex-col items-center gap-2'>
              <span className={`${cls} block h-12 w-12 rounded-full`} />
              <span className='text-small text-latte'>{name}</span>
            </div>
          ))}
        </div>
      </Section>

      <Section title='Type'>
        <Numeral value={93} deg className='text-hero' />
        <Numeral value={61} deg dim className='text-hero' />
        <Pair
          className='text-pair'
          items={[
            { value: 27, unit: 's', className: 'text-sage' },
            { value: 31.0, decimals: 1, unit: 'g' },
          ]}
        />
        <Pair
          separator={false}
          className='text-figure'
          items={[
            { value: 28, unit: 's' },
            { value: 36.4, decimals: 1, unit: 'g' },
          ]}
        />
        <Numeral value={9.1} decimals={1} unit='bar' className='text-figure-sm text-latte' />
        <p className='text-title font-display m-0'>Classic 9 bar</p>
        <p className='text-section font-display m-0'>Last shot</p>
        <p className='text-name m-0'>Steam</p>
        <p className='text-lead text-latte m-0'>Open the steam knob</p>
        <p className='text-body m-0'>Body: a sentence that explains what a setting does.</p>
        <p className='text-small text-latte m-0'>Small: help, captions, dates, nav words.</p>
        <p className='text-axis text-latte m-0'>Axis 13: chart axes and phase names</p>
      </Section>

      <Section title='Glyphs'>
        <div className='grid grid-cols-8 gap-x-6 gap-y-5'>
          {GLYPH_NAMES.map(name => (
            <div key={name} className='flex flex-col items-center gap-1' title={name}>
              <Glyph name={name} size={26} />
              <span className='text-axis text-latte'>{name}</span>
            </div>
          ))}
        </div>
      </Section>

      <Section title='Discs and glyph buttons'>
        <div className='flex flex-wrap items-center justify-center gap-10'>
          <Disc glyph='play' label='Start' hint='Start' />
          <Disc kind='stop' label='Stop' />
          <Disc kind='progress' progress={0.62} label='Progress' />
          <Disc kind='progress' progress={0.4} queued label='Queued' />
          <Disc kind='glass' glyph='flush' label='Flush' />
          <Disc glyph='check' label='Save' />
          <Disc kind='glass' glyph='power' label='Turn on' />
          <Disc glyph='play' label='Disabled' disabled />
        </div>
        <div className='flex items-center gap-4'>
          <GlyphButton glyph='minus' label='Lower' />
          <GlyphButton glyph='plus' label='Raise' />
          <GlyphButton glyph='chevL' label='Previous' />
          <GlyphButton glyph='chevR' label='Next' />
          <GlyphButton glyph='flush' label='Flush' tone='cream' />
          <GlyphButton glyph='power' label='Power' />
          <GlyphButton glyph='more' label='More' pressed />
        </div>
      </Section>

      <Section title='Capsules and words'>
        <div className='flex flex-wrap items-center justify-center gap-6'>
          <Capsule>Save</Capsule>
          <Capsule kind='glass'>Import</Capsule>
          <Capsule disabled>Saving</Capsule>
        </div>
        <div className='flex flex-wrap items-center justify-center gap-8'>
          <TextLink>Duplicate</TextLink>
          <TextLink tone='cream'>Export</TextLink>
          <TextLink tone='danger'>Delete</TextLink>
        </div>
        <p className='text-body text-latte m-0 max-w-[440px] text-center'>
          A sentence with an{' '}
          <TextLink inline href='#'>
            inline link
          </TextLink>{' '}
          that keeps its underline.
        </p>
      </Section>

      <Section title='Tabs'>
        <Tabs
          ariaLabel='Mode'
          value={tab}
          onChange={setTab}
          items={[
            { value: 'brew', label: 'Brew' },
            { value: 'steam', label: 'Steam' },
            { value: 'water', label: 'Water' },
          ]}
        />
        <Choice
          ariaLabel='Series'
          value={choice}
          onChange={setChoice}
          items={[
            { value: 'pressure', label: 'Pressure' },
            { value: 'flow', label: 'Flow' },
          ]}
        />
      </Section>

      <Section title='Rows'>
        <div className='w-full max-w-[640px]'>
          <ListRow
            href='#'
            selected
            trailing={<Sparkline points={CLASSIC} tone='honey' label='Pressure curve' />}
          >
            <span className='text-body block'>Classic 9 bar</span>
            <span className='text-small text-latte block'>36 g in 30 s at 93°</span>
          </ListRow>
          <ListRow href='#' trailing={<Sparkline points={CLASSIC.map(v => v * 0.7)} />}>
            <span className='text-small text-latte block'>07:48, Turbo shot</span>
            <Pair
              separator={false}
              className='text-figure-sm'
              items={[
                { value: 15, unit: 's' },
                { value: 44.8, decimals: 1, unit: 'g' },
              ]}
            />
          </ListRow>
          <ListRow trailing={<span className='text-latte'>92%</span>}>Blooming espresso</ListRow>
        </div>
      </Section>

      <Section title='Fields'>
        <div className='w-full max-w-[640px]'>
          <Field label='Brew temperature' help='The boiler target for brewing.'>
            {id => <Input id={id} type='number' defaultValue='93' unit='°C' width={140} />}
          </Field>
          <Field label='Language'>
            {id => (
              <Select
                id={id}
                width={200}
                options={[
                  { value: 'en', label: 'English' },
                  { value: 'ro', label: 'Română' },
                ]}
              />
            )}
          </Field>
          <Field label='Standby after brewing'>
            {id => <Toggle id={id} checked={on} onChange={setOn} />}
          </Field>
          <Field label='Dose' error='Between 5 and 30 g.'>
            <Stepper
              value={dose}
              unit='g'
              onChange={setDose}
              decrementLabel='Less'
              incrementLabel='More'
            />
          </Field>
          <Field label='Notes' layout='stack'>
            {id => <TextArea id={id} placeholder='Taste, grind, beans' />}
          </Field>
        </div>
        <Ruler value={0.62} width={300} label={<Numeral value={62} unit='%' />} ariaLabel='62%' />
      </Section>

      <Section title='The Bloom on a Stage'>
        <BloomDemo />
        <div className='flex items-end gap-10'>
          <BloomMark size={22} fill={0.2} />
          <BloomMark size={48} />
          <BloomMark size={96} />
        </div>
      </Section>

      <Section title='Side arcs'>
        <div className='flex items-center gap-10'>
          <SideArc side='left' radius={140} value={78} moving />
          <SideArc side='left' radius={140} value={93} />
          <SideArc side='right' radius={140} value={9} />
          <SideArc side='left' radius={140} state='error' />
        </div>
      </Section>

      <Section title='Recorder chart'>
        <div className='w-full max-w-[640px]'>
          <RecorderChart
            samples={samples}
            phases={PHASES}
            show={show}
            window={[25, 32]}
            targetWeight={36}
          />
          <RecorderLegend
            show={show}
            onToggle={k => setShow(s => ({ ...s, [k]: !s[k] }))}
            className='mt-4'
          />
        </div>
      </Section>

      <Section title='States'>
        <EmptyState title='No shots yet' action={<TextLink href='/'>Back to the machine</TextLink>}>
          Your shots appear here after the first brew.
        </EmptyState>
        <ErrorState title='The history could not be loaded' action={<TextLink>Try again</TextLink>}>
          Check that the machine is on the same network.
        </ErrorState>
        <Loading />
        <InlineNotice tone='info'>The scale reconnects by itself.</InlineNotice>
        <InlineNotice tone='warning'>Water low.</InlineNotice>
        <InlineNotice tone='error'>The profile could not be saved.</InlineNotice>
      </Section>

      <Section title='Dialog, sheet, popover'>
        <div className='flex gap-8'>
          <TextLink onClick={() => setDialog(true)}>Open dialog</TextLink>
          <TextLink onClick={() => setSheet(true)}>Open sheet</TextLink>
          <button
            ref={anchor}
            type='button'
            className='am-link'
            aria-expanded={pop}
            onClick={() => setPop(v => !v)}
          >
            Open popover
          </button>
        </div>
        <Dialog open={dialog} onClose={() => setDialog(false)} title='Delete this profile?'>
          <p className='text-latte m-0 text-center'>Classic 9 bar is removed from the machine.</p>
          <div className='am-dialog__actions'>
            <Capsule onClick={() => setDialog(false)}>Delete</Capsule>
            <TextLink onClick={() => setDialog(false)}>Keep it</TextLink>
          </div>
        </Dialog>
        <Sheet open={sheet} onClose={() => setSheet(false)} title='Favourites'>
          <ListRow onClick={() => setSheet(false)} selected>
            Classic 9 bar
          </ListRow>
          <ListRow onClick={() => setSheet(false)}>Turbo shot</ListRow>
        </Sheet>
        <Popover open={pop} onClose={() => setPop(false)} anchor={anchor} ariaLabel='Favourites'>
          <ListRow onClick={() => setPop(false)} selected>
            Classic 9 bar
          </ListRow>
          <ListRow onClick={() => setPop(false)}>Turbo shot</ListRow>
        </Popover>
      </Section>
    </div>
  );
}
