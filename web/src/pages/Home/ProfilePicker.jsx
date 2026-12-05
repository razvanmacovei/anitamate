import { useContext, useRef, useState } from 'preact/hooks';
import { useLingui } from '@lingui/react/macro';
import { ApiServiceContext } from '../../services/ApiService.js';
import { useProfileList } from '../../services/hooks.js';
import { Glyph, ListRow, Popover, Sheet, TextLink } from '../../ui/index.js';

/**
 * The profile name inside the instrument (spec 5.3). While idle it opens the favourites: a popover
 * from the name on desktop, a bottom sheet on phones, both with "All profiles" at the end.
 * Choosing one selects it on the machine (req:profiles:select).
 */
export function ProfilePicker({ name, selectedId, desk, enabled, className = '' }) {
  const { t } = useLingui();
  const apiService = useContext(ApiServiceContext);
  const { profiles, loading } = useProfileList();
  const [open, setOpen] = useState(false);
  const trigger = useRef(null);
  const label = name || t({ message: 'Default', context: 'profile' });
  const size = desk ? 'text-[30px]' : 'text-[23px]';

  if (!enabled) {
    return (
      <div className={`font-display text-ink truncate leading-[1.2] ${size} ${className}`}>
        {label}
      </div>
    );
  }

  const favourites = profiles.filter(p => p.favorite);
  const close = () => setOpen(false);
  const select = id => {
    close();
    if (id !== selectedId) apiService?.request({ tp: 'req:profiles:select', id }).catch(() => {});
  };

  const list = (
    <div className='flex flex-col'>
      {favourites.map(p => (
        <ListRow key={p.id} onClick={() => select(p.id)} selected={p.id === selectedId}>
          <span
            className={`font-display text-ink block truncate text-left ${desk ? 'text-h3' : 'text-[22px] leading-[1.2]'}`}
          >
            {p.label}
          </span>
        </ListRow>
      ))}
      {!loading && favourites.length === 0 && (
        <p className='text-caption text-roast py-3 font-medium'>
          {t`No favourites yet. Mark a profile as a favourite in the list to pick it here.`}
        </p>
      )}
      <TextLink href='/profiles' className='mt-3 self-start' onClick={close}>
        {t`All profiles`}
      </TextLink>
    </div>
  );

  return (
    <>
      <button
        ref={trigger}
        type='button'
        className={`font-display text-ink inline-flex items-center gap-2 leading-[1.2] transition-transform duration-(--am-dur-press) ease-out active:scale-(--am-press-scale) motion-reduce:active:opacity-70 ${size} ${className}`}
        aria-haspopup='dialog'
        aria-expanded={open}
        aria-label={t`Profile ${label}, choose another`}
        onClick={() => setOpen(o => !o)}
      >
        <span className='truncate'>{label}</span>
        <Glyph name='chevronDown' size={desk ? 22 : 20} className='text-roast shrink-0' />
      </button>
      {desk ? (
        <Popover
          open={open}
          onClose={close}
          anchor={trigger}
          ariaLabel={t`Favourites`}
          className='min-w-[260px] pl-8 text-left'
        >
          {list}
        </Popover>
      ) : (
        <Sheet open={open} onClose={close} title={t`Favourites`} className='pl-[44px] text-left'>
          {list}
        </Sheet>
      )}
    </>
  );
}
