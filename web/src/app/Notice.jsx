import { Glyph } from '../ui/Glyph.jsx';

const VARIANTS = {
  info: { glyph: 'info', color: 'text-latte' },
  warning: { glyph: 'alert', color: 'text-honey' },
  error: { glyph: 'alert', color: 'text-coral' },
};

// Readable inline note in the v3 language: a hairline glyph and latte text, no box; the variant
// only colours the glyph. Centred on the column as a block.
export function Notice({ variant = 'info', children }) {
  const { glyph, color } = VARIANTS[variant];
  return (
    <div
      role={variant === 'info' ? undefined : 'alert'}
      className='text-small text-latte mx-auto flex w-fit max-w-full items-start gap-3 py-2'
    >
      <Glyph name={glyph} size={20} className={`${color} mt-[1px] shrink-0`} />
      <span>{children}</span>
    </div>
  );
}
