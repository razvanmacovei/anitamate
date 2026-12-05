import { Glyph } from '../../ui/Glyph.jsx';

// A notice as type on paper (no tinted box): a Nunito 600 headline with the panel's glyphs,
// a roast sentence under it. error = rust "!", warning = roast "!", success = ink check.
const GLYPH = {
  error: { name: 'alert', className: 'text-rust' },
  warning: { name: 'alert', className: 'text-roast' },
  success: { name: 'check', className: 'text-ink' },
};

export function InfoNote({ title, tone = 'primary', children }) {
  const glyph = GLYPH[tone];
  return (
    <div
      className='flex items-start gap-2 py-2'
      role={tone === 'error' ? 'alert' : tone === 'primary' ? undefined : 'status'}
    >
      {glyph ? (
        <Glyph name={glyph.name} size={18} className={`mt-[2px] flex-none ${glyph.className}`} />
      ) : null}
      <div className='min-w-0'>
        {title && <p className='text-label text-ink m-0'>{title}</p>}
        {children && (
          <div
            className={`text-roast text-[15px] leading-[1.5] font-medium ${title ? 'mt-1' : ''}`}
          >
            {children}
          </div>
        )}
      </div>
    </div>
  );
}
