import './profiles.css';
import { useLocation } from 'preact-iso';
import { useCallback, useEffect, useLayoutEffect, useRef, useState } from 'preact/hooks';
import { Trans, useLingui } from '@lingui/react/macro';
import { useProfileList } from '../../services/hooks.js';
import { useIsDesktop } from '../useMediaQuery.js';
import { EmptyState } from '../States.jsx';
import { ConfirmDialog } from './ConfirmDialog.jsx';
import { ProfileEditor } from './ProfileEditor.jsx';
import { ProfileListPane } from './ProfileListPane.jsx';

// The list column keeps its scroll position when a row opens another profile (the route, and so
// the page component, changes).
let listScroll = 0;

/**
 * Profiles (spec 5.4). Phone: the list at /profiles, the editor as its own page at /profiles/:id.
 * Desktop: the list on the left and the editor on the right for both routes; /profiles opens the
 * profile in use. Leaving an editor with unsaved changes asks first.
 *
 * @param {object} props
 * @param {string|null} props.editorId the route's profile id ('new' for a new one), null on /profiles
 */
export function ProfilesPage({ editorId }) {
  const desktop = useIsDesktop();
  if (!desktop) {
    return editorId ? <ProfileEditor key={editorId} id={editorId} /> : <ProfileListPane />;
  }
  return <SplitView editorId={editorId} />;
}

function SplitView({ editorId }) {
  const { t } = useLingui();
  const location = useLocation();
  const { profiles, loading } = useProfileList();
  const dirty = useRef(false);
  const [leaveTo, setLeaveTo] = useState(null);
  const aside = useRef(null);

  // /profiles shows the profile in use (or the first one); fixed once chosen so a selection
  // made from the list does not swap the editor under the user's hands.
  const [fallbackId, setFallbackId] = useState(null);
  useEffect(() => {
    if (editorId || loading) return;
    if (fallbackId && profiles.some(p => p.id === fallbackId)) return;
    const pick = profiles.find(p => p.selected) ?? profiles[0];
    setFallbackId(pick?.id ?? null);
  }, [editorId, loading, profiles, fallbackId]);
  const id = editorId ?? fallbackId;

  const onDirtyChange = useCallback(value => {
    dirty.current = value;
  }, []);

  // Any link inside the list (rows, "New profile") asks before dropping unsaved edits.
  const onClickCapture = e => {
    if (!dirty.current || e.defaultPrevented || e.button !== 0) return;
    if (e.metaKey || e.ctrlKey || e.shiftKey || e.altKey) return;
    const link = e.target.closest?.('a[href]');
    const href = link?.getAttribute('href');
    if (!href || !href.startsWith('/') || href === location.path) return;
    e.preventDefault();
    e.stopPropagation();
    setLeaveTo(href);
  };

  const onDeleted = useCallback(
    deletedId => {
      if (deletedId === id) {
        dirty.current = false;
        setFallbackId(null);
        location.route('/profiles');
      }
    },
    [id, location],
  );

  useLayoutEffect(() => {
    const el = aside.current;
    if (!el) return undefined;
    el.scrollTop = listScroll;
    const onScroll = () => {
      listScroll = el.scrollTop;
    };
    el.addEventListener('scroll', onScroll, { passive: true });
    return () => el.removeEventListener('scroll', onScroll);
  }, []);

  return (
    <div className='pf-split'>
      <aside
        ref={aside}
        className='pf-split__list'
        aria-label={t`Profile list`}
        onClickCapture={onClickCapture}
      >
        <ProfileListPane openId={id} onDeleted={onDeleted} />
      </aside>
      <section className='pf-split__editor' aria-label={t`Profile editor`}>
        {id ? (
          <ProfileEditor key={id} id={id} embedded onDirtyChange={onDirtyChange} />
        ) : (
          !loading && (
            <EmptyState title={t`No profile open`}>
              <Trans>Pick a profile on the left, or create a new one.</Trans>
            </EmptyState>
          )
        )}
      </section>
      <ConfirmDialog
        open={!!leaveTo}
        onClose={() => setLeaveTo(null)}
        title={t`Leave without saving?`}
        confirmLabel={t`Discard changes`}
        cancelLabel={t`Keep editing`}
        onConfirm={() => {
          const to = leaveTo;
          dirty.current = false;
          setLeaveTo(null);
          if (to) location.route(to);
        }}
      >
        <Trans>The changes to this profile are not saved yet.</Trans>
      </ConfirmDialog>
    </div>
  );
}
