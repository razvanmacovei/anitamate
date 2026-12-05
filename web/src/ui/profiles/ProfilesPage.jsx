import './profiles.css';
import { useLocation } from 'preact-iso';
import { useCallback, useEffect, useRef, useState } from 'preact/hooks';
import { Trans, useLingui } from '@lingui/react/macro';
import { ConfirmDialog } from './ConfirmDialog.jsx';
import { ProfileEditor } from './ProfileEditor.jsx';
import { ProfileListPane } from './ProfileListPane.jsx';

/**
 * Profiles (plan 7.2): one centred column at every width. /profiles is the list, /profiles/:id and
 * /profiles/new the editor as its own page.
 *
 * @param {object} props
 * @param {string|null} props.editorId the route's profile id ('new' for a new one), null on /profiles
 */
export function ProfilesPage({ editorId }) {
  if (!editorId) return <ProfileListPane />;
  return <EditorPage key={editorId} id={editorId} />;
}

/**
 * The editor with its "leave without saving" guard: while there are unsaved changes, a click on
 * any link of the app (the nav included) asks first, and closing or reloading the tab warns.
 */
function EditorPage({ id }) {
  const { t } = useLingui();
  const location = useLocation();
  const dirty = useRef(false);
  const [leaveTo, setLeaveTo] = useState(null);

  const onDirtyChange = useCallback(value => {
    dirty.current = value;
  }, []);

  useEffect(() => {
    const onClick = e => {
      if (!dirty.current || e.defaultPrevented || e.button !== 0) return;
      if (e.metaKey || e.ctrlKey || e.shiftKey || e.altKey) return;
      const link = e.target.closest?.('a[href]');
      if (!link || (link.target && link.target !== '_self') || link.hasAttribute('download'))
        return;
      const href = link.getAttribute('href');
      if (!href || !href.startsWith('/') || href === location.path) return;
      e.preventDefault();
      e.stopPropagation();
      setLeaveTo(href);
    };
    const onBeforeUnload = e => {
      if (!dirty.current) return;
      e.preventDefault();
      e.returnValue = '';
    };
    document.addEventListener('click', onClick, true);
    window.addEventListener('beforeunload', onBeforeUnload);
    return () => {
      document.removeEventListener('click', onClick, true);
      window.removeEventListener('beforeunload', onBeforeUnload);
    };
  }, [location.path]);

  return (
    <>
      <ProfileEditor id={id} onDirtyChange={onDirtyChange} />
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
    </>
  );
}
