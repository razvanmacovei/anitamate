import { Glyph } from '../../ui/Glyph.jsx';

// A notice as type on the ground (no tinted box): a cream headline with the panel's glyphs, a latte
// sentence under it. error = coral alert, warning = honey alert, success = cream check. The block
// is centred on the column; its lines stay beside the glyph.
const GLYPH = {
  error: { name: 'alert', className: 'text-coral' },
  warning: { name: 'alert', className: 'text-honey' },
  success: { name: 'check', className: 'text-cream' },
};

export function InfoNote({ title, tone = 'primary', children }) {
  const glyph = GLYPH[tone];
  return (
    <div
      className='mx-auto flex w-fit max-w-full items-start gap-3 py-2'
      role={tone === 'error' ? 'alert' : tone === 'primary' ? undefined : 'status'}
    >
      {glyph ? (
        <Glyph name={glyph.name} size={18} className={`mt-[2px] flex-none ${glyph.className}`} />
      ) : null}
      <div className='min-w-0'>
        {title && <p className='text-body text-cream m-0'>{title}</p>}
        {children && (
          <div className={`text-small text-latte ${title ? 'mt-1' : ''}`}>{children}</div>
        )}
      </div>
    </div>
  );
}
