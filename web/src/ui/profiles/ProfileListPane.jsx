import Sortable from 'sortablejs';
import { memo } from 'preact/compat';
import { useCallback, useContext, useEffect, useId, useMemo, useRef, useState } from 'preact/hooks';
import { Plural, Trans, useLingui } from '@lingui/react/macro';
import { ApiServiceContext } from '../../services/ApiService.js';
import { isSystemProfile } from '../../utils/systemProfiles.js';
import { buildStatisticsProfileHref } from '../../pages/Statistics/utils/statisticsRoute.js';
import { ListRow, Sparkline } from '../ListRow.jsx';
import { Pair } from '../Numeral.jsx';
import { TextLink } from '../Controls.jsx';
import { Input } from '../Field.jsx';
import { PageTitle } from '../PageTitle.jsx';
import { EmptyState, InlineNotice, Loading } from '../States.jsx';
import { ConfirmDialog } from './ConfirmDialog.jsx';
import { useProfileActions } from './useProfileActions.js';
import {
  decimalsFor,
  displayLabel,
  moveToEdge,
  profileSummary,
  reorderWithinGroup,
  sparklinePoints,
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

function MoreGlyph() {
  return (
    <svg width='20' height='20' viewBox='0 0 20 20' aria-hidden='true'>
      <circle cx='4' cy='10' r='1.7' fill='currentColor' />
      <circle cx='10' cy='10' r='1.7' fill='currentColor' />
      <circle cx='16' cy='10' r='1.7' fill='currentColor' />
    </svg>
  );
}

function ProfileRow({
  profile,
  care,
  open,
  actionsOpen,
  pending,
  isFirst,
  isLast,
  favoriteDisabled,
  unfavoriteDisabled,
  onToggleActions,
  onSelect,
  onFavorite,
  onDuplicate,
  onExport,
  onDelete,
  onMove,
  dragState,
}) {
  const { t } = useLingui();
  const label = displayLabel(profile, care);
  const summary = profileSummary(profile);
  const spark = useMemo(() => sparklinePoints(profile.phases), [profile.phases]);
  const visiblePending = useDelayedValue(pending, PENDING_VISUAL_DELAY_MS);
  const busy = Boolean(pending);
  const actionsId = `pf-actions-${useId()}`;
  const press = useRef(null);
  const suppressClick = useRef(false);
  const isSystem = isSystemProfile(profile.id);
  const favoriteToggleDisabled = profile.favorite ? unfavoriteDisabled : favoriteDisabled;

  const clearPress = () => {
    clearTimeout(press.current?.timer);
    press.current = null;
  };

  // Long press on a phone reveals the actions (spec 5.4). The sparkline is the drag handle.
  const onPointerDown = e => {
    if (e.pointerType !== 'touch' || e.target.closest('.pf-handle')) return;
    clearPress();
    press.current = {
      x: e.clientX,
      y: e.clientY,
      timer: setTimeout(() => {
        suppressClick.current = true;
        press.current = null;
        onToggleActions(profile.id);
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

  const figures = [];
  if (summary.temperature > 0)
    figures.push({
      value: summary.temperature,
      unit: '°C',
      decimals: decimalsFor(summary.temperature),
    });
  if (summary.weight)
    figures.push({ value: summary.weight, unit: 'g', decimals: decimalsFor(summary.weight) });
  if (summary.duration > 0)
    figures.push({
      value: summary.duration,
      unit: 's',
      decimals: decimalsFor(summary.duration),
    });

  const minutes = Math.round(summary.duration / 60);
  const seconds = Math.round(summary.duration);
  const about = summary.duration >= 90 ? t`about ${minutes} min` : t`about ${seconds} s`;

  // Spoken name of the row: the digit cells of the figures would otherwise read one by one.
  const spoken = [
    label,
    profile.selected ? t`in use` : null,
    care
      ? profile.description || null
      : figures.map(f => `${f.value} ${f.unit}`).join(', ') || null,
  ]
    .filter(Boolean)
    .join(', ');

  const statsHref = buildStatisticsProfileHref({ source: 'gaggimate', profileName: profile.label });
  const deleteDisabled = profile.selected;

  return (
    <li
      className={`pf-item ${visiblePending ? 'pf-item--pending' : ''} ${actionsOpen ? 'pf-item--actions' : ''}`}
      data-id={profile.id}
      aria-busy={busy}
    >
      <ListRow
        href={`/profiles/${profile.id}`}
        selected={profile.selected}
        className='pf-row'
        aria-current={open ? 'page' : undefined}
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
        trailing={
          <span className='pf-handle' aria-hidden='true'>
            <Sparkline points={spark.points} max={1} xMax={spark.duration || 1} />
          </span>
        }
      >
        <span className='font-display text-ink block truncate text-[22px] leading-[1.2]'>
          {label}
        </span>
        {care ? (
          <span className='text-caption text-roast mt-1 block truncate font-medium'>
            {profile.description || (
              <>
                <Plural value={summary.phases} one='# phase' other='# phases' />, {about}
              </>
            )}
          </span>
        ) : figures.length > 0 ? (
          <Pair
            separator={false}
            className='text-figure-sm text-roast mt-1 block'
            items={figures}
          />
        ) : null}
      </ListRow>
      <button
        type='button'
        className='pf-more'
        aria-label={t`Actions for ${label} profile`}
        aria-expanded={actionsOpen}
        aria-controls={actionsId}
        disabled={busy}
        onClick={() => onToggleActions(profile.id)}
      >
        <MoreGlyph />
      </button>
      <div id={actionsId} className='pf-actions' data-open={actionsOpen} inert={!actionsOpen}>
        <div className='pf-actions__inner'>
          <div className='pf-actions__links'>
            {profile.selected ? (
              <span className='text-caption text-roast'>
                <Trans>In use</Trans>
              </span>
            ) : (
              <TextLink
                disabled={busy}
                onClick={() => onSelect(profile.id, profile.selected)}
                aria-label={t`Select ${label} profile`}
              >
                <Trans>Use this profile</Trans>
              </TextLink>
            )}
            <TextLink
              disabled={favoriteToggleDisabled || busy}
              aria-pressed={profile.favorite}
              title={
                favoriteToggleDisabled
                  ? profile.favorite
                    ? t`At least one favourite stays`
                    : t`Ten favourites at most`
                  : undefined
              }
              onClick={() => onFavorite(profile.id, !profile.favorite)}
            >
              {profile.favorite ? t`Unfavourite` : t`Favourite`}
            </TextLink>
            <TextLink disabled={busy} onClick={() => onDuplicate(profile.id)}>
              <Trans>Duplicate</Trans>
            </TextLink>
            <TextLink disabled={busy} onClick={() => onExport(profile)}>
              <Trans>Export</Trans>
            </TextLink>
            <TextLink href={statsHref}>
              <Trans>Statistics</Trans>
            </TextLink>
            <TextLink
              disabled={isFirst || busy}
              onClick={() => onMove(profile.id, 'top')}
              aria-label={t`Move ${label} to top`}
            >
              <Trans>Move to top</Trans>
            </TextLink>
            <TextLink
              disabled={isLast || busy}
              onClick={() => onMove(profile.id, 'bottom')}
              aria-label={t`Move ${label} to bottom`}
            >
              <Trans>Move to bottom</Trans>
            </TextLink>
            {!isSystem && (
              <TextLink
                tone='rust'
                disabled={deleteDisabled || busy}
                title={deleteDisabled ? t`The selected profile can't be deleted` : undefined}
                onClick={() => onDelete(profile)}
                aria-label={t`Delete ${label} profile`}
              >
                <Trans>Delete</Trans>
              </TextLink>
            )}
          </div>
        </div>
      </div>
    </li>
  );
}

// Rows whose props did not change skip rendering, e.g. on another row's select (GM-292).
const MemoProfileRow = memo(ProfileRow);

/** One group (Favourites, All profiles, Care) with its own drag-to-reorder list. */
function Group({ title, items, care, disabledDrag, onReorder, dragState, rowProps }) {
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
      // Press and hold the sparkline for 300 ms (spec 5.4); a quick tap still opens the editor.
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
    <section className='pf-group'>
      <h2 className='text-caption text-roast m-0 font-sans'>{title}</h2>
      <ul ref={list} className='pf-list' role='list'>
        {items.map((p, i) => (
          <MemoProfileRow
            key={p.id}
            profile={p}
            care={care}
            isFirst={i === 0}
            isLast={i === items.length - 1}
            actionsOpen={rowProps.actionsId === p.id}
            open={rowProps.openId === p.id}
            pending={rowProps.pendingById[p.id]}
            favoriteDisabled={rowProps.favoriteDisabled}
            unfavoriteDisabled={rowProps.unfavoriteDisabled}
            onToggleActions={rowProps.onToggleActions}
            onSelect={rowProps.onSelect}
            onFavorite={rowProps.onFavorite}
            onDuplicate={rowProps.onDuplicate}
            onExport={rowProps.onExport}
            onDelete={rowProps.onDelete}
            onMove={rowProps.onMove}
            dragState={dragState}
          />
        ))}
      </ul>
    </section>
  );
}

/**
 * The profile list (spec 5.4): title with "New profile", groups by caption (Favourites, All
 * profiles, Care), typographic rows with figures and a sparkline, the rust index on the profile
 * in use. Row actions open with a long press (phone) or the "..." button (desktop, on hover or
 * focus). Hold the sparkline to reorder. Import, export and delete all sit under the list.
 *
 * @param {object} props
 * @param {string|null} [props.openId] profile shown in the editor next to the list (desktop)
 * @param {(id: string) => void} [props.onDeleted]
 */
export function ProfileListPane({ openId = null, onDeleted }) {
  const { t } = useLingui();
  const apiService = useContext(ApiServiceContext);
  const actions = useProfileActions();
  const { profiles, loading, setProfiles } = actions;
  const [search, setSearch] = useState('');
  const [actionsId, setActionsId] = useState(null);
  const [confirm, setConfirm] = useState(null); // {kind: 'one', profile} | {kind: 'all'}
  const [importNote, setImportNote] = useState(null);
  const fileInput = useRef(null);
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

  const onToggleActions = useCallback(id => setActionsId(cur => (cur === id ? null : id)), []);
  const onDelete = useCallback(profile => setConfirm({ kind: 'one', profile }), []);
  const onDuplicate = useCallback(
    async id => {
      await actions.duplicate(id);
      setActionsId(null);
    },
    // eslint-disable-next-line react-hooks/exhaustive-deps
    [actions.duplicate],
  );

  // Escape closes an open action line.
  useEffect(() => {
    if (!actionsId) return undefined;
    const onKey = e => {
      if (e.key === 'Escape') setActionsId(null);
    };
    document.addEventListener('keydown', onKey);
    return () => document.removeEventListener('keydown', onKey);
  }, [actionsId]);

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

  const rowProps = {
    actionsId,
    openId,
    pendingById: actions.pendingById,
    favoriteDisabled: actions.favoriteDisabled,
    unfavoriteDisabled: actions.unfavoriteDisabled,
    onToggleActions,
    onSelect: actions.select,
    onFavorite: actions.setFavorite,
    onDuplicate,
    onExport: actions.exportOne,
    onDelete,
    onMove,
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
    if (c.kind === 'all') {
      setConfirm(null);
      await actions.clearAll();
      return;
    }
    setConfirm(null);
    const ok = await actions.remove(c.profile.id);
    if (ok) onDeleted?.(c.profile.id);
  };

  const dragOff = !!search.trim();
  // Keep the last request on screen while the dialog fades out.
  const lastConfirm = useRef(null);
  if (confirm) lastConfirm.current = confirm;
  const shown = confirm ?? lastConfirm.current;
  const confirmLabel = shown?.kind === 'one' ? displayLabel(shown.profile, true) : '';

  return (
    <div className='pf-listpane'>
      <PageTitle
        title={t`Profiles`}
        actions={
          <TextLink href='/profiles/new'>
            <Trans>New profile</Trans>
          </TextLink>
        }
      />

      {loading ? (
        <Loading>
          <Trans>Loading profiles</Trans>
        </Loading>
      ) : profiles.length === 0 ? (
        <EmptyState
          title={t`No profiles yet`}
          action={
            <TextLink href='/profiles/new'>
              <Trans>New profile</Trans>
            </TextLink>
          }
        >
          <Trans>Create one, or import a file below.</Trans>
        </EmptyState>
      ) : (
        <>
          {profiles.length >= SEARCH_FROM && (
            <div className='mt-6'>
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
            <p className='text-body text-roast mt-8'>
              <Trans>No profile matches this search.</Trans>
            </p>
          )}
        </>
      )}

      <div className='pf-listpane__tools'>
        <input
          ref={fileInput}
          type='file'
          className='hidden'
          accept='.json,application/json,.tcl'
          aria-label={t`Select a JSON file containing profile data to import`}
          onChange={onFile}
        />
        <div className='flex flex-wrap items-baseline gap-x-[22px] gap-y-3'>
          <TextLink onClick={() => fileInput.current?.click()}>
            <Trans>Import</Trans>
          </TextLink>
          <TextLink onClick={actions.exportAll} disabled={!profiles.length}>
            <Trans>Export all</Trans>
          </TextLink>
          <TextLink
            tone='rust'
            onClick={() => setConfirm({ kind: 'all' })}
            disabled={!profiles.length}
          >
            <Trans>Delete all</Trans>
          </TextLink>
        </div>
        <p className='text-caption text-roast mt-3 font-medium'>
          <Trans>Imports AnitaMate, Gaggiuino and Meticulous JSON, and Decent .tcl files.</Trans>
        </p>
        {importNote &&
          (importNote.count > 0 ? (
            <p className='text-caption text-ink mt-2' role='status'>
              <Plural
                value={importNote.count}
                one='Imported # profile'
                other='Imported # profiles'
              />
            </p>
          ) : (
            <InlineNotice tone='error' className='mt-2'>
              <Trans>The file held no profile the machine could read.</Trans>
            </InlineNotice>
          ))}
      </div>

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
