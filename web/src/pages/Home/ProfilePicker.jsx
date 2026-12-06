import { useContext, useMemo, useRef, useState } from 'preact/hooks';
import { createPortal } from 'preact/compat';
import { useLingui } from '@lingui/react/macro';
import { ApiServiceContext } from '../../services/ApiService.js';
import { useProfileList } from '../../services/hooks.js';
import { formatFigure, ListRow, Popover, Sheet, TextLink, useIsPhone } from '../../ui/index.js';
import { decimalsFor, profileSummary } from '../../ui/profiles/profileModel.js';

const BESIDE = ['left', 'bottom'];

/** "30 s | 36 g" under a favourite's name (round 9): time, then yield; whichever exists. */
function figuresOf(profile) {
  const { duration, weight } = profileSummary(profile);
  const parts = [];
  if (duration > 0) parts.push(`${formatFigure(duration, decimalsFor(duration))} s`);
  if (weight) parts.push(`${formatFigure(weight, decimalsFor(weight))} g`);
  return parts.join(' | ');
}

/**
 * The profile name on the Stage (prototype SCR.brew, the name at 152): a bare word, a glass
 * capsule behind it on hover and press. It opens the favourites: on wide screens a popover beside
 * the Stage (never over the hero and the Start disc; under the Stage when there is no room at the
 * sides), on phones a bottom sheet, both with "All profiles" at the end. Each favourite is its name
 * and "30 s | 36 g" under it, nothing more (round 9). Choosing one selects it on
 * the machine (req:profiles:select). Both are portalled to the body: the name sits in a StageText,
 * whose nowrap, size and pointer-events: none must not reach the list.
 */
export function ProfilePicker({ name, selectedId, enabled }) {
  const { t } = useLingui();
  const apiService = useContext(ApiServiceContext);
  const { profiles, loading } = useProfileList();
  const phone = useIsPhone();
  const [open, setOpen] = useState(false);
  const trigger = useRef(null);
  const stage = useMemo(
    () => ({
      get current() {
        return trigger.current?.closest('.am-stage') ?? trigger.current;
      },
    }),
    [],
  );
  const label = name || t({ message: 'Default', context: 'profile' });

  if (!enabled) return <span className='hm-name'>{label}</span>;

  const favourites = profiles.filter(p => p.favorite);
  const close = () => setOpen(false);
  const select = id => {
    close();
    if (id !== selectedId) apiService?.request({ tp: 'req:profiles:select', id }).catch(() => {});
  };

  const list = (
    <div className='flex flex-col items-stretch text-center'>
      {favourites.map(p => {
        const figures = figuresOf(p);
        return (
          <ListRow
            key={p.id}
            onClick={() => select(p.id)}
            aria-current={p.id === selectedId ? 'true' : undefined}
          >
            <span className='text-name text-cream block truncate text-center'>
              {p.id === selectedId && (
                <span
                  aria-hidden='true'
                  className='bg-cream mr-2 inline-block h-1.5 w-1.5 rounded-full align-[0.2em]'
                />
              )}
              {p.label}
            </span>
            {figures && (
              <span className='text-small text-latte mt-0.5 block text-center tabular-nums'>
                {figures}
              </span>
            )}
          </ListRow>
        );
      })}
      {!loading && favourites.length === 0 && (
        <p className='text-small text-latte py-3'>
          {t`No favourites yet. Mark a profile as a favourite in the list to pick it here.`}
        </p>
      )}
      <TextLink href='/profiles' className='mt-3 self-center' onClick={close}>
        {t`All profiles`}
      </TextLink>
    </div>
  );

  return (
    <>
      <button
        ref={trigger}
        type='button'
        className='hm-name hm-name--btn'
        aria-haspopup='dialog'
        aria-expanded={open}
        aria-label={t`Profile ${label}, choose another`}
        onClick={() => setOpen(o => !o)}
      >
        {label}
      </button>
      {createPortal(
        phone ? (
          <Sheet open={open} onClose={close} title={t`Favourites`}>
            {list}
          </Sheet>
        ) : (
          <Popover
            open={open}
            onClose={close}
            anchor={trigger}
            reference={stage}
            placement='right'
            fallbackPlacements={BESIDE}
            ariaLabel={t`Favourites`}
            className='min-w-[280px]'
          >
            {list}
          </Popover>
        ),
        document.body,
      )}
    </>
  );
}
