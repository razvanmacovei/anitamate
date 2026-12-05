import Sortable from 'sortablejs';
import { memo } from 'preact/compat';
import { useCallback, useContext, useEffect, useId, useMemo, useRef, useState } from 'preact/hooks';
import { Plural, Trans, useLingui } from '@lingui/react/macro';
import { ApiServiceContext } from '../../services/ApiService.js';
import { isSystemProfile } from '../../utils/systemProfiles.js';
import { buildStatisticsProfileHref } from '../../pages/Statistics/utils/statisticsRoute.js';
import { ListRow } from '../ListRow.jsx';
import { formatFigure } from '../Numeral.jsx';
import { GlyphButton, TextLink } from '../Controls.jsx';
import { Input } from '../Field.jsx';
import { PageTitle } from '../PageTitle.jsx';
import { EmptyState, InlineNotice, Loading } from '../States.jsx';
import { ActionMenu } from './ActionMenu.jsx';
import { ConfirmDialog } from './ConfirmDialog.jsx';
import { ProfileArt } from './ProfileArt.jsx';
import { useProfileActions } from './useProfileActions.js';
import {
  decimalsFor,
  displayLabel,
  moveToEdge,
  profileSummary,
  reorderWithinGroup,
} from './profileModel.js';

const PENDING_VISUAL_DELAY_MS = 200;
const LONG_PRESS_MS = 500;
const SEARCH_FROM = 9; // the search field appears once the list is longer than a screen

// The pending look (row at half opacity) only after 200 ms, so fast requests never flicker.
function useDelayedValue(value, delayMs) {
  const [delayed, setDelayed] = useState();
  useEffect(() => {
    if (!value) {
      setDelayed(undefined);
      return undefined;
    }
    const timer = setTimeout(() => setDelayed(value), delayMs);
    return () => clearTimeout(timer);
  }, [value, delayMs]);
  return value ? delayed : undefined;
}

/** "36 g in 30 s at 93°": one quiet latte line, as on the panel's profiles screen. Plain Nunito, so
 *  a small "g" never sits against a digit and no degree ring floats in the middle of a sentence. */
function Specs({ summary }) {
  const temp =
    summary.temperature > 0
      ? `${formatFigure(summary.temperature, decimalsFor(summary.temperature))}°`
      : null;
  const weight = summary.weight
    ? `${formatFigure(summary.weight, decimalsFor(summary.weight))} g`
    : null;
  const time =
    summary.duration > 0
      ? `${formatFigure(summary.duration, decimalsFor(summary.duration))} s`
      : null;
  if (weight && time && temp)
    return (
      <Trans>
        {weight} in {time} at {temp}
      </Trans>
    );
  if (weight && time)
    return (
      <Trans>
        {weight} in {time}
      </Trans>
    );
  if (time && temp)
    return (
      <Trans>
        {time} at {temp}
      </Trans>
    );
  return time ?? weight ?? temp;
}

function ProfileRow({ profile, care, actionsOpen, pending, onToggleActions, dragState }) {
  const { t } = useLingui();
  const label = displayLabel(profile, care);
  const summary = profileSummary(profile);
  const visiblePending = useDelayedValue(pending, PENDING_VISUAL_DELAY_MS);
  const busy = Boolean(pending);
  const press = useRef(null);
  const more = useRef(null);
  const suppressClick = useRef(false);

  const clearPress = () => {
    clearTimeout(press.current?.timer);
    press.current = null;
  };

  // Long press on a phone opens the actions too. The art is the drag handle.
  const onPointerDown = e => {
    if (e.pointerType !== 'touch' || e.target.closest('.pf-handle')) return;
    clearPress();
    press.current = {
      x: e.clientX,
      y: e.clientY,
      timer: setTimeout(() => {
        suppressClick.current = true;
        press.current = null;
        onToggleActions(profile.id, more.current?.querySelector('button'));
      }, LONG_PRESS_MS),
    };
  };
  const onPointerMove = e => {
    const p = press.current;
    if (p && Math.hypot(e.clientX - p.x, e.clientY - p.y) > 8) clearPress();
  };
  const onClick = e => {
    if (suppressClick.current || dragState.current.justDragged) {
      suppressClick.current = false;
      e.preventDefault();
      e.stopPropagation();
    }
  };

  const minutes = Math.round(summary.duration / 60);
  const seconds = Math.round(summary.duration);
  const about = summary.duration >= 90 ? t`about ${minutes} min` : t`about ${seconds} s`;

  // Spoken name of the row: the digit cells of the figures would otherwise read one by one.
  const figures = [
    summary.weight ? `${summary.weight} g` : null,
    summary.duration > 0 ? `${summary.duration} s` : null,
    summary.temperature > 0 ? `${summary.temperature} °C` : null,
  ].filter(Boolean);
  const spoken = [
    label,
    profile.selected ? t`in use` : null,
    care ? profile.description || null : figures.join(', ') || null,
  ]
    .filter(Boolean)
    .join(', ');

  return (
    <li
      className={`pf-item ${visiblePending ? 'pf-item--pending' : ''}`}
      data-id={profile.id}
      aria-busy={busy}
    >
      <ListRow
        href={`/profiles/${profile.id}`}
        className='pf-row'
        aria-current={profile.selected ? 'true' : undefined}
        aria-label={spoken}
        onClick={onClick}
        onPointerDown={onPointerDown}
        onPointerMove={onPointerMove}
        onPointerUp={clearPress}
        onPointerCancel={clearPress}
        onContextMenu={e => {
          if (e.pointerType === 'touch' || press.current || suppressClick.current)
            e.preventDefault();
        }}
        trailing={<span className='pf-row__room' aria-hidden='true' />}
      >
        <span className='pf-row__body'>
          <span className='pf-handle' aria-hidden='true'>
            <ProfileArt phases={profile.phases} size={48} />
          </span>
          <span className='pf-row__text'>
            <span className='pf-row__name'>
              {profile.selected && <span className='pf-row__dot' aria-hidden='true' />}
              {label}
            </span>
            <span className='pf-row__specs'>
              {care ? (
                profile.description || (
                  <>
                    <Plural value={summary.phases} one='# phase' other='# phases' />, {about}
                  </>
                )
              ) : (
                <Specs summary={summary} />
              )}
            </span>
          </span>
        </span>
      </ListRow>
      <span ref={more} className='pf-more'>
        <GlyphButton
          glyph='more'
          size={22}
          label={t`Actions for ${label} profile`}
          aria-expanded={actionsOpen}
          aria-haspopup='dialog'
          disabled={busy}
          onClick={e => onToggleActions(profile.id, e.currentTarget)}
        />
      </span>
    </li>
  );
}

// Rows whose props did not change skip rendering, e.g. on another row's select (GM-292).
const MemoProfileRow = memo(ProfileRow);

/** One group (Favourites, All profiles, Care) with its own drag-to-reorder list. */
function Group({ title, items, care, disabledDrag, onReorder, dragState, rowProps }) {
  const labelId = `pf-group-${useId()}`;
  const list = useRef(null);
  const sortable = useRef(null);
  const reorder = useRef(onReorder);
  reorder.current = onReorder;

  useEffect(() => {
    const el = list.current;
    if (!el) return undefined;
    sortable.current = Sortable.create(el, {
      handle: '.pf-handle',
      draggable: '.pf-item',
      // Press and hold the art for 300 ms; a quick tap still opens the editor.
      delay: 300,
      touchStartThreshold: 6,
      forceFallback: true,
      fallbackOnBody: true,
      fallbackTolerance: 3,
      animation: 150,
      easing: 'cubic-bezier(0.23, 1, 0.32, 1)',
      ghostClass: 'pf-item--ghost',
      chosenClass: 'pf-item--chosen',
      dragClass: 'pf-item--drag',
      onStart: () => {
        dragState.current.dragging = true;
      },
      onEnd: evt => {
        const { item, from, oldIndex, newIndex } = evt;
        dragState.current.dragging = false;
        dragState.current.justDragged = true;
        setTimeout(() => {
          dragState.current.justDragged = false;
        }, 60);
        // Read the new order, then put the node back: Preact owns the DOM and re-renders it.
        const ids = [...from.querySelectorAll(':scope > .pf-item')].map(li => li.dataset.id);
        from.removeChild(item);
        from.insertBefore(item, from.children[oldIndex] ?? null);
        if (oldIndex === newIndex) return;
        reorder.current(ids);
      },
    });
    return () => {
      sortable.current?.destroy();
      sortable.current = null;
    };
  }, [dragState]);

  useEffect(() => {
    sortable.current?.option('disabled', disabledDrag);
  }, [disabledDrag]);

  if (!items.length) return null;
  return (
    <section className='pf-group' aria-labelledby={labelId}>
      <h2 id={labelId} className='pf-group__label'>
        {title}
      </h2>
      <ul ref={list} className='pf-list' role='list'>
        {items.map(p => (
          <MemoProfileRow
            key={p.id}
            profile={p}
            care={care}
            actionsOpen={rowProps.actionsId === p.id}
            pending={rowProps.pendingById[p.id]}
            onToggleActions={rowProps.onToggleActions}
            dragState={dragState}
          />
        ))}
      </ul>
    </section>
  );
}

/** The actions of one profile, in the order of the old action line. */
function useRowMenu({ profile, edge, actions, onDuplicate, onDelete, onMove }) {
  const { t } = useLingui();
  if (!profile) return [];
  const label = displayLabel(profile, true);
  const busy = Boolean(actions.pendingById[profile.id]);
  const favoriteToggleDisabled = profile.favorite
    ? actions.unfavoriteDisabled
    : actions.favoriteDisabled;
  const items = [
    profile.selected
      ? { key: 'use', note: true, label: t`In use` }
      : {
          key: 'use',
          label: t`Use this profile`,
          ariaLabel: t`Select ${label} profile`,
          disabled: busy,
          onClick: () => actions.select(profile.id, profile.selected),
        },
    {
      key: 'fav',
      label: profile.favorite ? t`Unfavourite` : t`Favourite`,
      pressed: !!profile.favorite,
      disabled: favoriteToggleDisabled || busy,
      title: favoriteToggleDisabled
        ? profile.favorite
          ? t`At least one favourite stays`
          : t`Ten favourites at most`
        : undefined,
      onClick: () => actions.setFavorite(profile.id, !profile.favorite),
    },
    {
      key: 'dup',
      label: t`Duplicate`,
      disabled: busy,
      onClick: () => onDuplicate(profile.id),
    },
    { key: 'export', label: t`Export`, disabled: busy, onClick: () => actions.exportOne(profile) },
    {
      key: 'stats',
      label: t`Statistics`,
      href: buildStatisticsProfileHref({ source: 'gaggimate', profileName: profile.label }),
    },
    {
      key: 'top',
      label: t`Move to top`,
      ariaLabel: t`Move ${label} to top`,
      disabled: edge.first || busy,
      onClick: () => onMove(profile.id, 'top'),
    },
    {
      key: 'bottom',
      label: t`Move to bottom`,
      ariaLabel: t`Move ${label} to bottom`,
      disabled: edge.last || busy,
      onClick: () => onMove(profile.id, 'bottom'),
    },
  ];
  if (!isSystemProfile(profile.id)) {
    items.push({
      key: 'delete',
      label: t`Delete`,
      tone: 'danger',
      ariaLabel: t`Delete ${label} profile`,
      disabled: profile.selected || busy,
      title: profile.selected ? t`The selected profile can't be deleted` : undefined,
      onClick: () => onDelete(profile),
    });
  }
  return items;
}

/**
 * The profile list (plan 7.2): one centred column. "New profile", "Import" and "Export all" as
 * words at the top; groups (Favourites, All profiles, Care) under small latte labels; rows with the
 * profile's art, its name and "36 g in 30 s at 93°"; the profile in use carries the cream dot.
 * The "more" glyph on a row (or a long press on phones) opens its actions: a popover, a sheet on
 * phones. Hold the art to reorder. "Delete all" closes the list, in coral, behind a confirmation.
 */
export function ProfileListPane() {
  const { t } = useLingui();
  const apiService = useContext(ApiServiceContext);
  const actions = useProfileActions();
  const { profiles, loading, setProfiles } = actions;
  const [search, setSearch] = useState('');
  const [actionsId, setActionsId] = useState(null);
  const [confirm, setConfirm] = useState(null); // {kind: 'one', profile} | {kind: 'all'}
  const [importNote, setImportNote] = useState(null);
  const fileInput = useRef(null);
  const menuAnchor = useRef(null);
  const dragState = useRef({ dragging: false, justDragged: false });

  // Debounced persistence of the order (300 ms), flushed on unmount (legacy behaviour).
  const orderTimer = useRef(null);
  const pendingOrder = useRef(null);
  const persistOrder = useCallback(
    ordered => {
      pendingOrder.current = ordered.map(p => p.id);
      clearTimeout(orderTimer.current);
      orderTimer.current = setTimeout(async () => {
        const order = pendingOrder.current;
        orderTimer.current = null;
        if (!order) return;
        try {
          await apiService.request({ tp: 'req:profiles:reorder', order });
        } catch {
          // The next list load shows the machine's order.
        }
      }, 300);
    },
    [apiService],
  );
  useEffect(
    () => () => {
      if (orderTimer.current) {
        clearTimeout(orderTimer.current);
        if (pendingOrder.current) {
          apiService
            .request({ tp: 'req:profiles:reorder', order: pendingOrder.current })
            .catch(() => {});
        }
      }
    },
    [apiService],
  );

  const onReorder = useCallback(
    ids =>
      setProfiles(prev => {
        const next = reorderWithinGroup(prev, ids);
        persistOrder(next);
        return next;
      }),
    [setProfiles, persistOrder],
  );
  const onMove = useCallback(
    (id, edge) =>
      setProfiles(prev => {
        const next = moveToEdge(prev, id, edge);
        if (next !== prev) persistOrder(next);
        return next;
      }),
    [setProfiles, persistOrder],
  );

  const onToggleActions = useCallback((id, anchorEl) => {
    if (anchorEl) menuAnchor.current = anchorEl;
    setActionsId(cur => (cur === id ? null : id));
  }, []);
  const onDelete = useCallback(profile => setConfirm({ kind: 'one', profile }), []);
  const onDuplicate = useCallback(
    async id => {
      await actions.duplicate(id);
    },
    // eslint-disable-next-line react-hooks/exhaustive-deps
    [actions.duplicate],
  );

  const filtered = useMemo(() => {
    const q = search.trim().toLowerCase();
    if (!q) return profiles;
    return profiles.filter(
      p => p.label?.toLowerCase().includes(q) || p.description?.toLowerCase().includes(q),
    );
  }, [profiles, search]);

  const groups = useMemo(
    () => ({
      favorites: filtered.filter(p => p.favorite && !p.utility),
      others: filtered.filter(p => !p.favorite && !p.utility),
      care: filtered.filter(p => p.utility),
    }),
    [filtered],
  );

  // The profile whose menu is open, and whether it is first or last in its group.
  const menuProfile = actionsId ? profiles.find(p => p.id === actionsId) : null;
  const menuGroup = menuProfile
    ? [groups.favorites, groups.others, groups.care].find(g => g.some(p => p.id === actionsId))
    : null;
  const menuIndex = menuGroup ? menuGroup.findIndex(p => p.id === actionsId) : -1;
  const menuItems = useRowMenu({
    profile: menuProfile,
    edge: { first: menuIndex === 0, last: menuGroup ? menuIndex === menuGroup.length - 1 : true },
    actions,
    onDuplicate,
    onDelete,
    onMove,
  });
  // Keep the last menu on screen while it closes.
  const lastMenu = useRef({ items: [], label: '' });
  if (menuProfile)
    lastMenu.current = {
      items: menuItems,
      label: displayLabel(menuProfile, !!menuProfile.utility),
    };

  const rowProps = {
    actionsId,
    pendingById: actions.pendingById,
    onToggleActions,
  };

  const onFile = async e => {
    const file = e.currentTarget.files?.[0];
    e.currentTarget.value = '';
    if (!file) return;
    setImportNote(null);
    const count = await actions.importFile(file);
    setImportNote({ count });
  };

  const confirmDelete = async () => {
    const c = confirm;
    if (!c) return;
    setConfirm(null);
    if (c.kind === 'all') {
      await actions.clearAll();
      return;
    }
    await actions.remove(c.profile.id);
  };

  const dragOff = !!search.trim();
  // Keep the last request on screen while the dialog fades out.
  const lastConfirm = useRef(null);
  if (confirm) lastConfirm.current = confirm;
  const shown = confirm ?? lastConfirm.current;
  const confirmLabel = shown?.kind === 'one' ? displayLabel(shown.profile, true) : '';

  return (
    <div className='pf-listpane'>
      <input
        ref={fileInput}
        type='file'
        className='hidden'
        accept='.json,application/json,.tcl'
        aria-label={t`Select a JSON file containing profile data to import`}
        onChange={onFile}
      />
      <PageTitle
        title={t`Profiles`}
        actions={
          <>
            <TextLink href='/profiles/new' tone='cream'>
              <Trans>New profile</Trans>
            </TextLink>
            <TextLink
              onClick={() => fileInput.current?.click()}
              title={t`Imports AnitaMate, Gaggiuino and Meticulous JSON, and Decent .tcl files.`}
            >
              <Trans>Import</Trans>
            </TextLink>
            {profiles.length > 0 && (
              <TextLink onClick={actions.exportAll}>
                <Trans>Export all</Trans>
              </TextLink>
            )}
          </>
        }
      />
      {importNote &&
        (importNote.count > 0 ? (
          <p className='pf-note' role='status'>
            <Plural value={importNote.count} one='Imported # profile' other='Imported # profiles' />
          </p>
        ) : (
          <InlineNotice tone='error' className='pf-note'>
            <Trans>The file held no profile the machine could read.</Trans>
          </InlineNotice>
        ))}

      {loading ? (
        <Loading>
          <Trans>Loading profiles</Trans>
        </Loading>
      ) : profiles.length === 0 ? (
        <EmptyState
          title={t`No profiles yet`}
          action={
            <TextLink href='/profiles/new' tone='cream'>
              <Trans>New profile</Trans>
            </TextLink>
          }
        >
          <Trans>Imports AnitaMate, Gaggiuino and Meticulous JSON, and Decent .tcl files.</Trans>
        </EmptyState>
      ) : (
        <>
          {profiles.length >= SEARCH_FROM && (
            <div className='pf-search'>
              <Input
                type='search'
                width='100%'
                placeholder={t`Find a profile`}
                aria-label={t`Find a profile`}
                value={search}
                onInput={e => setSearch(e.currentTarget.value)}
              />
            </div>
          )}
          <Group
            title={t`Favourites`}
            items={groups.favorites}
            disabledDrag={dragOff}
            onReorder={onReorder}
            dragState={dragState}
            rowProps={rowProps}
          />
          <Group
            title={t`All profiles`}
            items={groups.others}
            disabledDrag={dragOff}
            onReorder={onReorder}
            dragState={dragState}
            rowProps={rowProps}
          />
          <Group
            title={t`Care`}
            items={groups.care}
            care
            disabledDrag={dragOff}
            onReorder={onReorder}
            dragState={dragState}
            rowProps={rowProps}
          />
          {filtered.length === 0 && (
            <p className='pf-note'>
              <Trans>No profile matches this search.</Trans>
            </p>
          )}
          <div className='pf-listpane__foot'>
            <TextLink tone='danger' onClick={() => setConfirm({ kind: 'all' })}>
              <Trans>Delete all</Trans>
            </TextLink>
          </div>
        </>
      )}

      <ActionMenu
        open={!!menuProfile}
        onClose={() => setActionsId(null)}
        anchor={menuAnchor}
        title={lastMenu.current.label}
        ariaLabel={t`Actions for ${lastMenu.current.label} profile`}
        items={lastMenu.current.items}
      />

      <ConfirmDialog
        open={!!confirm}
        onClose={() => setConfirm(null)}
        title={shown?.kind === 'all' ? t`Delete all profiles?` : t`Delete ${confirmLabel}?`}
        confirmLabel={shown?.kind === 'all' ? t`Delete all` : t`Delete`}
        onConfirm={confirmDelete}
      >
        {shown?.kind === 'all' ? (
          <Trans>
            Every profile is removed from the machine, except the one in use and the built-in ones.
          </Trans>
        ) : (
          <Trans>The profile is removed from the machine.</Trans>
        )}
      </ConfirmDialog>
    </div>
  );
}
