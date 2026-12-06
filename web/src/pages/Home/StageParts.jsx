import { useLingui } from '@lingui/react/macro';
import { Glyph, Numeral, StageText } from '../../ui/index.js';

// Type sizes on the Stage, in the 480 design space, with the smallest px each may shrink to on a
// phone (the panel's sizes: top line 18, name 22, line 20, hero 120, pair 64).
export const SIZE = {
  top: { size: 18, min: 15 },
  name: { size: 22, min: 18 },
  line: { size: 20, min: 16 },
  hero: { size: 120, min: 84 },
  pair: { size: 64, min: 46 },
};

const round = v => (Number.isFinite(v) ? Math.round(v) : null);

/** A glyph that follows the text it sits in (1 em), for arrows and the alert inside a line. */
export function InlineGlyph({ name, className = '', strokeWidth = 1.7 }) {
  return (
    <Glyph
      name={name}
      size={20}
      strokeWidth={strokeWidth}
      className={`hm-inline-glyph ${className}`}
    />
  );
}

/** The small round dot before "Ready", a verdict or the last shot. */
export function Dot({ tone = 'sage' }) {
  return <span className={`hm-dot hm-dot--${tone}`} aria-hidden='true' />;
}

/** "• Ready" (sage dot, cream word): the boiler is at the mode's temperature. */
export function ReadyWord({ y, text, size = SIZE.line, className = '' }) {
  return (
    <StageText y={y} {...size} className={`text-cream ${className}`}>
      <span className='hm-inline'>
        <Dot tone='sage' />
        {text}
      </span>
    </StageText>
  );
}

/** "↑ 93°": where the boiler is going (honey arrow, latte target). */
export function TargetLine({ y, target, warming, className = '' }) {
  const { t } = useLingui();
  const tg = round(target);
  return (
    <StageText y={y} {...SIZE.line} className={`text-latte ${className}`}>
      <span
        className='hm-inline'
        role='img'
        aria-label={warming ? t`Heating to ${tg} degrees` : t`Cooling to ${tg} degrees`}
      >
        <InlineGlyph name={warming ? 'up' : 'down'} className='text-honey' />
        <span aria-hidden='true'>{tg}°</span>
      </span>
    </StageText>
  );
}

/** "62° ↑ 93°": the live boiler and where it is going (the menu, Done while the boiler recovers). */
export function RiseLine({ y, current, target, size = SIZE.top }) {
  const { t } = useLingui();
  const c = round(current);
  const tg = round(target);
  const up = Number(current) < Number(target);
  return (
    <StageText y={y} {...size} className='text-latte'>
      <span
        className='hm-inline hm-inline--wide'
        role='img'
        aria-label={
          up ? t`Boiler ${c} degrees, heating to ${tg}` : t`Boiler ${c} degrees, cooling to ${tg}`
        }
      >
        <span aria-hidden='true'>{c}°</span>
        <InlineGlyph name={up ? 'up' : 'down'} className='text-honey' />
        <span aria-hidden='true' className='text-cream'>
          {tg}°
        </span>
      </span>
    </StageText>
  );
}

/**
 * The hero number at 272: a temperature with the hairline degree ring (digits centred, the ring
 * hangs to the right), or a value with a small unit. `dim` is the travelling hero (72 %); it
 * brightens to cream over 600 ms when it arrives (the ready moment).
 */
export function Hero({ value, decimals = 0, unit, deg = false, dim = false, heroRef, label }) {
  return (
    <StageText y={272} font='display' {...SIZE.hero} className='text-cream'>
      <span ref={heroRef} className={deg ? 'hm-hero hm-hero--deg' : 'hm-hero'}>
        <Numeral
          value={value}
          decimals={decimals}
          unit={unit}
          deg={deg}
          dim={dim}
          unitScale={unit ? 0.24 : undefined}
          label={label}
        />
      </span>
    </StageText>
  );
}

/** The hairline at the bottom edge (454): opens the menu from any mode screen. */
export function Handle({ onClick }) {
  const { t } = useLingui();
  return (
    <button type='button' className='hm-handle' onClick={onClick} aria-label={t`Menu`}>
      <span className='hm-handle__line' aria-hidden='true' />
    </button>
  );
}
