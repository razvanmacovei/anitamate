import { ApiServiceContext, machine } from '../../services/ApiService.js';
import { useCallback, useEffect, useRef, useState, useContext, useMemo } from 'preact/hooks';
import { computed } from '@preact/signals';
import { useLocation } from 'preact-iso';
import { useLingui } from '@lingui/react/macro';
import { plural } from '@lingui/core/macro';
import { parseBinaryShot } from './parseBinaryShot.js';
import { parseBinaryIndex, indexToShotList } from './parseBinaryIndex.js';
import { downloadJson } from '../../utils/download.js';
import { clock24hSignal } from '../../utils/dashboardManager.js';
import { toExportShot } from './exportShot.js';
import ConfirmDeleteModal from './ConfirmDeleteModal.jsx';
import { ShotRow } from './ShotRow.jsx';
import { daysAgo, groupByDay } from './shotView.js';
import { TextLink } from '../../ui/Controls.jsx';
import { Glyph } from '../../ui/Glyph.jsx';
import { Input, Select } from '../../ui/Field.jsx';
import { Choice } from '../../ui/Tabs.jsx';
import { Ruler } from '../../ui/Ruler.jsx';
import { EmptyState, ErrorState, InlineNotice, Loading } from '../../ui/States.jsx';
import { useIsDesktop, useReducedMotion } from '../../ui/useMediaQuery.js';

const connected = computed(() => machine.value.connected);

// Delete-all runs on its own firmware task; give up waiting for its completion event after this long
const DELETE_ALL_TIMEOUT_MS = 5 * 60 * 1000;
const PAGE_SIZE = 10;

function padId(id) {
  // Pad ID to 6 digits with zeros to match backend filename format
  return String(id).padStart(6, '0');
}

export function ShotHistory() {
  const { t } = useLingui();
  const desk = useIsDesktop();
  const reduced = useReducedMotion();
  const { query } = useLocation();
  const apiService = useContext(ApiServiceContext);
  const [history, setHistory] = useState([]);
  const [loading, setLoading] = useState(true);
  const [loadFailed, setLoadFailed] = useState(false);
  const [searchTerm, setSearchTerm] = useState('');
  const [sortBy, setSortBy] = useState('date'); // date, rating, profile, duration, volume, id
  const [sortOrder, setSortOrder] = useState('desc'); // asc, desc
  const [filterBy, setFilterBy] = useState('all'); // all, rated, unrated
  const [visibleCount, setVisibleCount] = useState(PAGE_SIZE);
  const [toolsOpen, setToolsOpen] = useState(false);
  const [openId, setOpenId] = useState(null);
  const [notice, setNotice] = useState(null); // {tone, text}
  const [deletingAll, setDeletingAll] = useState(false);
  const [showDeleteAllModal, setShowDeleteAllModal] = useState(false);
  const [exporting, setExporting] = useState(false);
  const [exportProgress, setExportProgress] = useState({ current: 0, total: 0 });
  const [deletingFiltered, setDeletingFiltered] = useState(false);
  const [deleteFilteredProgress, setDeleteFilteredProgress] = useState({ current: 0, total: 0 });
  const [showDeleteFilteredModal, setShowDeleteFilteredModal] = useState(false);
  const loadHistoryAbortRef = useRef(null);
  const historyRef = useRef(history);
  historyRef.current = history;
  // Shot files being fetched, so a row that opens while its sparkline loads does not fetch twice
  const inFlightRef = useRef(new Map());
  // Cancel flag the sequential bulk loops (export, delete filtered) check between shots
  const bulkCancelRef = useRef(false);
  const unmountedRef = useRef(false);
  // Background loads pause while a bulk export or delete owns the device
  const busyRef = useRef(false);
  // Stop a running bulk loop and the background loads when the page is left
  useEffect(
    () => () => {
      bulkCancelRef.current = true;
      unmountedRef.current = true;
    },
    [],
  );

  const loadHistory = async () => {
    // Abort any in-flight fetch to prevent request pileup on the ESP32.
    loadHistoryAbortRef.current?.abort();
    const controller = new AbortController();
    loadHistoryAbortRef.current = controller;

    try {
      // Fetch binary index instead of websocket request
      const response = await fetch('/api/history/index.bin', { signal: controller.signal });
      if (!response.ok) {
        if (response.status === 404) {
          // Index doesn't exist, show empty list with option to rebuild
          console.log('Shot index not found. You may need to rebuild it if shots exist.');
          setHistory([]);
          setLoadFailed(false);
          setLoading(false);
          return;
        }
        throw new Error(`HTTP ${response.status}`);
      }

      const arrayBuffer = await response.arrayBuffer();
      const indexData = parseBinaryIndex(arrayBuffer);
      const shotList = indexToShotList(indexData);

      // Preserve loaded state and data from existing shots
      setHistory(prev => {
        const existingMap = new Map(prev.map(shot => [shot.id, shot]));
        return shotList.map(newShot => {
          const existing = existingMap.get(newShot.id);
          if (existing && existing.loaded) {
            // Preserve loaded data but update metadata from index
            return {
              ...existing,
              // Update metadata that might have changed (like rating and volume)
              rating: newShot.rating,
              volume: newShot.volume,
              incomplete: newShot.incomplete,
            };
          }
          return newShot;
        });
      });
      setLoadFailed(false);
      setLoading(false);
    } catch (error) {
      if (error.name === 'AbortError') return; // Intentional abort, not an error.
      console.error('Failed to load shot history:', error);
      setHistory([]);
      setLoadFailed(true);
      setLoading(false);
    }
  };
  useEffect(() => {
    if (connected.value) {
      loadHistory();
    }
    return () => loadHistoryAbortRef.current?.abort();
  }, [connected.value]);

  // Fetches one .slog and merges it into the list (same merge rules as before)
  const loadShot = useCallback(id => {
    const target = historyRef.current.find(h => h.id === id);
    if (!target || target.loaded) return Promise.resolve();
    if (inFlightRef.current.has(id)) return inFlightRef.current.get(id);
    const run = (async () => {
      try {
        const resp = await fetch(`/api/history/${padId(id)}.slog`);
        if (!resp.ok) throw new Error(`HTTP ${resp.status}`);
        const buf = await resp.arrayBuffer();
        const parsed = parseBinaryShot(buf, id);
        parsed.incomplete = (target?.incomplete ?? false) || parsed.incomplete;
        if (target?.notes) parsed.notes = target.notes;
        if (unmountedRef.current) return;
        setHistory(prev =>
          prev.map(h =>
            h.id === id
              ? {
                  ...h,
                  ...parsed,
                  // Preserve index metadata over shot file data
                  volume: h.volume ?? parsed.volume, // Use index volume if available, fallback to shot volume
                  rating: h.rating ?? parsed.rating, // Use index rating if available
                  incomplete: h.incomplete ?? parsed.incomplete,
                  loaded: true,
                  loadError: false,
                }
              : h,
          ),
        );
      } catch (e) {
        console.error('Failed loading shot', e);
        if (!unmountedRef.current) {
          setHistory(prev => prev.map(h => (h.id === id ? { ...h, loadError: true } : h)));
        }
      } finally {
        inFlightRef.current.delete(id);
      }
    })();
    inFlightRef.current.set(id, run);
    return run;
  }, []);

  // Filtered and sorted history; filteredHistory is the full match list the bulk actions use
  const { visibleHistory, filteredHistory, totalFilteredItems } = useMemo(() => {
    let filtered = history;

    // Apply search filter
    if (searchTerm.trim()) {
      const search = searchTerm.toLowerCase().trim();
      filtered = filtered.filter(
        shot => shot.profile?.toLowerCase().includes(search) || shot.id.toString().includes(search),
      );
    }

    // Apply status filter
    switch (filterBy) {
      case 'rated':
        filtered = filtered.filter(shot => shot.rating && shot.rating > 0);
        break;
      case 'unrated':
        filtered = filtered.filter(shot => !shot.rating || shot.rating === 0);
        break;
      default: // 'all'
        break;
    }

    // Apply sorting (on a copy, so the list state is never reordered in place)
    filtered = [...filtered].sort((a, b) => {
      let comparison = 0;

      switch (sortBy) {
        case 'rating':
          comparison = (a.rating || 0) - (b.rating || 0);
          break;
        case 'profile':
          comparison = (a.profile || '').localeCompare(b.profile || '');
          break;
        case 'duration':
          comparison = a.duration - b.duration;
          break;
        case 'volume':
          comparison = (a.volume || 0) - (b.volume || 0);
          break;
        case 'id':
          comparison = parseInt(a.id, 10) - parseInt(b.id, 10);
          break;
        case 'date':
        default:
          if (a.timestamp >= 10000 && b.timestamp >= 10000) {
            comparison = a.timestamp - b.timestamp;
          } else if (a.timestamp >= 10000) {
            comparison = 1;
          } else if (b.timestamp >= 10000) {
            comparison = -1;
          } else {
            comparison = parseInt(a.id, 10) - parseInt(b.id, 10);
          }
      }

      return sortOrder === 'desc' ? -comparison : comparison;
    });

    return {
      visibleHistory: filtered.slice(0, visibleCount),
      filteredHistory: filtered,
      totalFilteredItems: filtered.length,
    };
  }, [history, searchTerm, filterBy, sortBy, sortOrder, visibleCount]);

  // The Machine page links its shots here as /history?shot=<id>: open that row once the index is
  // in, page far enough down to show it, then scroll it into view.
  const linkedShot = query?.shot ? String(query.shot) : null;
  const linkedDoneRef = useRef(null);
  const scrollToRef = useRef(null);
  useEffect(() => {
    if (!linkedShot || loading || linkedDoneRef.current === linkedShot) return;
    const index = filteredHistory.findIndex(s => s.id === linkedShot);
    if (index < 0) return;
    linkedDoneRef.current = linkedShot;
    scrollToRef.current = linkedShot;
    setOpenId(linkedShot);
    setVisibleCount(c => Math.max(c, Math.ceil((index + 1) / PAGE_SIZE) * PAGE_SIZE));
  }, [linkedShot, loading, filteredHistory]);
  useEffect(() => {
    const id = scrollToRef.current;
    if (!id || !visibleHistory.some(s => s.id === id)) return;
    const frame = requestAnimationFrame(() => {
      scrollToRef.current = null;
      document
        .getElementById(`shot-row-${id}`)
        ?.scrollIntoView({ block: 'center', behavior: reduced ? 'auto' : 'smooth' });
    });
    return () => cancelAnimationFrame(frame);
  }, [visibleHistory, reduced]);

  // Sparklines: fetch the shot files of the visible rows one at a time, newest first.
  // Sequential on purpose: parallel fetches pile up requests on the ESP32.
  useEffect(() => {
    let stopped = false;
    const pending = visibleHistory.filter(s => !s.loaded && !s.loadError).map(s => s.id);
    (async () => {
      for (const id of pending) {
        if (stopped || unmountedRef.current || busyRef.current) return;
        await loadShot(id);
      }
    })();
    return () => {
      stopped = true;
    };
  }, [visibleHistory, loadShot]);

  const historyCount = history.length;
  const busy = deletingAll || deletingFiltered || exporting;
  busyRef.current = busy;
  const filtersActive = searchTerm.trim() !== '' || filterBy !== 'all';

  const resetPaging = () => {
    setVisibleCount(PAGE_SIZE);
    setOpenId(null);
  };

  const onDelete = useCallback(
    async id => {
      setNotice(null);
      try {
        const resp = await apiService.request({ tp: 'req:history:delete', id });
        if (resp?.error) throw new Error(resp.error);
        setOpenId(null);
      } catch (error) {
        console.error('Failed to delete shot:', error);
        setNotice({ tone: 'error', text: t`Shot ${id} could not be deleted. Try again.` });
      }
      // Reload the index whatever happened so the list matches the device
      await loadHistory();
    },
    [apiService, t],
  );

  const onDeleteAll = useCallback(async () => {
    setNotice(null);
    setDeletingAll(true);
    let listenerId;
    let timeoutId;
    // Listen before sending: a small history can finish before the ack arrives
    const finished = new Promise((resolve, reject) => {
      listenerId = apiService.on('evt:history-delete-all', resolve);
      timeoutId = setTimeout(
        () => reject(new Error('Delete all timed out')),
        DELETE_ALL_TIMEOUT_MS,
      );
    });
    finished.catch(() => {});
    try {
      const resp = await apiService.request({ tp: 'req:history:delete-all' });
      if (resp?.error) {
        const reason = resp.error;
        setNotice({ tone: 'error', text: t`The history could not be deleted: ${reason}` });
      } else if (resp?.msg !== 'Delete started') {
        // Firmware without the async delete-all answers with neither msg nor error
        throw new Error('Delete all is not supported by this firmware');
      } else {
        const result = await finished;
        if (result.status !== 'completed') throw new Error('Delete all failed on the device');
        setSearchTerm('');
        resetPaging();
      }
    } catch (error) {
      console.error('Failed to delete shot history:', error);
      setNotice({ tone: 'error', text: t`The history could not be deleted. Try again.` });
    } finally {
      clearTimeout(timeoutId);
      apiService.off('evt:history-delete-all', listenerId);
      setShowDeleteAllModal(false);
      // Reload on failure too: a failed run may still have removed shots
      await loadHistory();
      setDeletingAll(false);
    }
  }, [apiService, t]);

  const onNotesChanged = useCallback(async () => {
    // Reload the index to get updated ratings
    await loadHistory();
  }, []);

  // Loads one full shot (samples + notes) for export; null on failure so one bad file doesn't abort the run
  const loadFullShotForExport = useCallback(
    async meta => {
      try {
        let full = meta.loaded && meta.samples ? { ...meta } : null;
        if (!full) {
          const resp = await fetch(`/api/history/${padId(meta.id)}.slog`);
          if (!resp.ok) return null;
          const buf = await resp.arrayBuffer();
          const parsed = parseBinaryShot(buf, meta.id);
          parsed.incomplete = meta.incomplete ?? parsed.incomplete;
          full = {
            ...meta,
            ...parsed,
            // Preserve index metadata over shot file data
            volume: meta.volume ?? parsed.volume,
            rating: meta.rating ?? parsed.rating,
            incomplete: meta.incomplete ?? parsed.incomplete,
          };
        }
        let notes = full.notes ?? null;
        try {
          const notesResp = await apiService.request({ tp: 'req:history:notes:get', id: meta.id });
          if (notesResp?.notes && Object.keys(notesResp.notes).length > 0) {
            notes =
              typeof notesResp.notes === 'string' ? JSON.parse(notesResp.notes) : notesResp.notes;
          }
        } catch {
          // Notes are optional, export the shot without them.
        }
        return toExportShot(full, notes);
      } catch {
        return null;
      }
    },
    [apiService],
  );

  const cancelBulk = useCallback(() => {
    bulkCancelRef.current = true;
  }, []);

  const onExportFiltered = useCallback(async () => {
    const targets = [...filteredHistory];
    if (targets.length === 0 || exporting || deletingAll || deletingFiltered) return;
    setNotice(null);
    bulkCancelRef.current = false;
    setExporting(true);
    setExportProgress({ current: 0, total: targets.length });
    const exported = [];
    let failed = 0;
    // Sequential on purpose: parallel fetches pile up requests on the ESP32
    for (let i = 0; i < targets.length; i++) {
      if (bulkCancelRef.current) break;
      const shot = await loadFullShotForExport(targets[i]);
      if (bulkCancelRef.current) break;
      if (shot) exported.push(shot);
      else failed++;
      setExportProgress({ current: i + 1, total: targets.length });
    }
    const cancelled = bulkCancelRef.current;
    setExporting(false);
    setExportProgress({ current: 0, total: 0 });
    if (cancelled) return;
    if (exported.length === 0) {
      setNotice({ tone: 'error', text: t`No shot could be exported. Try again.` });
      return;
    }
    const day = new Date().toISOString().slice(0, 10);
    void downloadJson(
      { exportedAt: new Date().toISOString(), count: exported.length, shots: exported },
      `shot-history-export-${day}.json`,
    );
    if (failed > 0) {
      const total = targets.length;
      const done = exported.length;
      setNotice({
        tone: 'warning',
        text: t`Exported ${done} of ${total} shots, ${failed} could not be read.`,
      });
    }
  }, [filteredHistory, exporting, deletingAll, deletingFiltered, loadFullShotForExport, t]);

  const onDeleteFiltered = useCallback(async () => {
    const targets = [...filteredHistory];
    if (targets.length === 0 || deletingFiltered || deletingAll || exporting) return;
    setNotice(null);
    bulkCancelRef.current = false;
    setDeletingFiltered(true);
    setDeleteFilteredProgress({ current: 0, total: targets.length });
    const failedIds = [];
    // One short request per shot keeps each slice on the device's web task small and cancellable
    for (let i = 0; i < targets.length; i++) {
      if (bulkCancelRef.current) break;
      try {
        const resp = await apiService.request({ tp: 'req:history:delete', id: targets[i].id });
        if (resp?.error) failedIds.push(targets[i].id);
      } catch {
        failedIds.push(targets[i].id);
      }
      if (bulkCancelRef.current) break;
      setDeleteFilteredProgress({ current: i + 1, total: targets.length });
    }
    const cancelled = bulkCancelRef.current;
    setShowDeleteFilteredModal(false);
    setDeletingFiltered(false);
    setDeleteFilteredProgress({ current: 0, total: 0 });
    // Keep the search term after a cancel or failures so the remaining matches stay visible
    const completed = !cancelled && failedIds.length === 0;
    if (completed) {
      setSearchTerm('');
      resetPaging();
    }
    await loadHistory();
    if (cancelled) return;
    if (failedIds.length > 0) {
      const done = targets.length - failedIds.length;
      const total = targets.length;
      const ids = failedIds.join(', ');
      setNotice({
        tone: 'error',
        text: t`Deleted ${done} of ${total} shots. These could not be deleted: ${ids}`,
      });
    }
  }, [filteredHistory, deletingFiltered, deletingAll, exporting, apiService, t]);

  const hour12 = !clock24hSignal.value;
  const grouped = sortBy === 'date';
  const groups = grouped ? groupByDay(visibleHistory) : [{ key: 'all', shots: visibleHistory }];

  const dayLabel = group => {
    if (!group.timestamp) return t`Without a date`;
    const ago = daysAgo(group.timestamp);
    if (ago === 0) return t`Today`;
    if (ago === 1) return t`Yesterday`;
    const d = new Date(group.timestamp * 1000);
    if (ago > 1 && ago < 7) return d.toLocaleDateString([], { weekday: 'long' });
    const sameYear = d.getFullYear() === new Date().getFullYear();
    return d.toLocaleDateString([], {
      weekday: 'long',
      day: 'numeric',
      month: 'long',
      year: sameYear ? undefined : 'numeric',
    });
  };

  if (loading) return <Loading />;

  if (loadFailed) {
    return (
      <ErrorState
        title={t`The history could not be loaded`}
        action={<TextLink onClick={loadHistory}>{t`Try again`}</TextLink>}
      >
        {t`Check that the machine is on and connected, then try again.`}
      </ErrorState>
    );
  }

  if (historyCount === 0) {
    return (
      <EmptyState title={t`No shots yet`} action={<TextLink href='/'>{t`Pull a shot`}</TextLink>}>
        {t`Every shot appears here as soon as it finishes.`}
      </EmptyState>
    );
  }

  const showTools = desk || toolsOpen || filtersActive;
  const sortOptions = [
    { value: 'date-desc', label: t`Newest first` },
    { value: 'date-asc', label: t`Oldest first` },
    { value: 'rating-desc', label: t`Highest rated` },
    { value: 'rating-asc', label: t`Lowest rated` },
    { value: 'profile-asc', label: t`Profile A to Z` },
    { value: 'profile-desc', label: t`Profile Z to A` },
    { value: 'duration-desc', label: t`Longest` },
    { value: 'duration-asc', label: t`Shortest` },
    { value: 'volume-desc', label: t`Heaviest yield` },
    { value: 'volume-asc', label: t`Lightest yield` },
    { value: 'id-desc', label: t`Highest number first` },
    { value: 'id-asc', label: t`Lowest number first` },
  ];
  const remaining = totalFilteredItems - visibleHistory.length;

  return (
    <div className='max-w-text mx-auto'>
      <div className='flex flex-col items-center gap-1 text-center'>
        <span className='text-small text-latte'>
          {filtersActive
            ? t`${totalFilteredItems} of ${historyCount} shots`
            : plural(historyCount, { one: '# shot', other: '# shots' })}
        </span>
        {!desk && !filtersActive && (
          <TextLink
            onClick={() => setToolsOpen(v => !v)}
            aria-expanded={showTools ? 'true' : 'false'}
          >
            {showTools ? t`Hide search` : t`Search and sort`}
          </TextLink>
        )}
      </div>

      {showTools && (
        <div className='mt-5 flex flex-col items-center gap-5'>
          <div className='flex w-full flex-wrap items-center justify-center gap-3'>
            <span className='relative flex min-w-0 flex-1 basis-56'>
              <Glyph
                name='search'
                size={18}
                className='text-latte pointer-events-none absolute top-1/2 left-3.5 z-10 -translate-y-1/2'
              />
              <Input
                type='search'
                aria-label={t`Search by profile or shot number`}
                placeholder={t`Search by profile or number`}
                value={searchTerm}
                onInput={e => {
                  setSearchTerm(e.currentTarget.value);
                  resetPaging();
                }}
                width='100%'
                className='[&_input]:pl-10'
              />
            </span>
            <Select
              aria-label={t`Sort`}
              value={`${sortBy}-${sortOrder}`}
              options={sortOptions}
              width={desk ? 210 : '100%'}
              onChange={e => {
                const [newSortBy, newSortOrder] = e.currentTarget.value.split('-');
                setSortBy(newSortBy);
                setSortOrder(newSortOrder);
                resetPaging();
              }}
            />
          </div>
          <Choice
            ariaLabel={t`Show`}
            value={filterBy}
            onChange={value => {
              setFilterBy(value);
              resetPaging();
            }}
            items={[
              { value: 'all', label: t`All shots` },
              { value: 'rated', label: t`Rated` },
              { value: 'unrated', label: t`Not rated` },
            ]}
          />
        </div>
      )}

      {notice && (
        <InlineNotice tone={notice.tone} className='mt-6 justify-center text-center'>
          {notice.text}
        </InlineNotice>
      )}

      {exporting && (
        <div className='mt-6 flex flex-col items-center' role='status'>
          <p className='text-small text-latte'>
            {exportProgress.total > 0
              ? t`Exporting shot ${exportProgress.current} of ${exportProgress.total}`
              : t`Preparing the export`}
          </p>
          <div className='mt-3 flex items-center gap-6'>
            <Ruler
              value={exportProgress.total > 0 ? exportProgress.current / exportProgress.total : 0}
              width={220}
              ticks={[]}
              target={false}
              ariaLabel={t`Export progress`}
            />
            <TextLink onClick={cancelBulk}>{t`Cancel`}</TextLink>
          </div>
        </div>
      )}

      {totalFilteredItems === 0 ? (
        <EmptyState
          title={t`No shots match`}
          action={
            <TextLink
              onClick={() => {
                setSearchTerm('');
                setFilterBy('all');
                resetPaging();
              }}
            >
              {t`Show all shots`}
            </TextLink>
          }
        >
          {t`Try another search or show all shots.`}
        </EmptyState>
      ) : (
        <div className='mt-4'>
          {groups.map(group => (
            <section key={group.key} className='mt-8 first:mt-4'>
              {grouped && (
                <h2 className='text-small text-latte text-center font-sans'>{dayLabel(group)}</h2>
              )}
              <ul className='mt-1'>
                {group.shots.map(shot => (
                  <ShotRow
                    key={shot.id}
                    shot={shot}
                    grouped={grouped}
                    open={openId === shot.id}
                    onToggle={() => setOpenId(id => (id === shot.id ? null : shot.id))}
                    hour12={hour12}
                    desk={desk}
                    onLoad={loadShot}
                    onDelete={onDelete}
                    onNotesChanged={onNotesChanged}
                  />
                ))}
              </ul>
            </section>
          ))}
        </div>
      )}

      {remaining > 0 && (
        <div className='mt-8 flex justify-center'>
          <TextLink onClick={() => setVisibleCount(c => c + PAGE_SIZE)}>
            {t`Show ${Math.min(PAGE_SIZE, remaining)} more`}
          </TextLink>
        </div>
      )}

      <div className='mt-16 flex flex-wrap items-baseline justify-center gap-x-8 gap-y-4'>
        <TextLink onClick={onExportFiltered} disabled={totalFilteredItems === 0 || busy}>
          {filtersActive
            ? plural(totalFilteredItems, { one: 'Export # shot', other: 'Export # shots' })
            : t`Export all shots`}
        </TextLink>
        {filtersActive && (
          <TextLink
            tone='danger'
            onClick={() =>
              // Nothing filtered out: use the single delete-all request instead of one per shot
              totalFilteredItems === historyCount
                ? setShowDeleteAllModal(true)
                : setShowDeleteFilteredModal(true)
            }
            disabled={totalFilteredItems === 0 || busy}
          >
            {plural(totalFilteredItems, { one: 'Delete # shot', other: 'Delete # shots' })}
          </TextLink>
        )}
        <TextLink
          tone='danger'
          onClick={() => setShowDeleteAllModal(true)}
          disabled={historyCount === 0 || busy}
        >
          {t`Delete all shots`}
        </TextLink>
      </div>

      <ConfirmDeleteModal
        open={showDeleteAllModal}
        title={t`Delete all shots?`}
        description={plural(historyCount, {
          one: 'This will permanently delete the only shot on the device. This cannot be undone.',
          other: 'This will permanently delete all # shots from the device. This cannot be undone.',
        })}
        confirmLabel={t`Delete all`}
        busy={deletingAll}
        onClose={() => setShowDeleteAllModal(false)}
        onConfirm={onDeleteAll}
      />

      <ConfirmDeleteModal
        open={showDeleteFilteredModal}
        title={t`Delete filtered shots?`}
        description={plural(totalFilteredItems, {
          one: 'This will permanently delete the # shot matching your current search and filters. This cannot be undone.',
          other:
            'This will permanently delete the # shots matching your current search and filters. This cannot be undone.',
        })}
        confirmLabel={plural(totalFilteredItems, {
          one: 'Delete # shot',
          other: 'Delete # shots',
        })}
        busy={deletingFiltered}
        progress={deleteFilteredProgress}
        onClose={() => setShowDeleteFilteredModal(false)}
        onConfirm={onDeleteFiltered}
        onCancelBusy={cancelBulk}
      />
    </div>
  );
}
