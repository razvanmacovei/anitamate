import { useState, useEffect, useRef, useContext, useCallback } from 'preact/hooks';
import { Trans, useLingui } from '@lingui/react/macro';
// Main StatisticsView orchestrator: wires hooks, toolbar, summary cards, and the detail section panel
import { ApiServiceContext } from '../../../../services/ApiService';
import { libraryService } from '../../../ShotAnalyzer/services/LibraryService';
import {
  ANALYZER_DB_KEYS,
  loadFromStorage,
  saveToStorage,
  normalizeCompareTargetDisplayMode,
  getPinnedProfiles,
  getPinnedShotsByProfile,
  toggleProfilePin,
  toggleShotPin,
} from '../../../ShotAnalyzer/utils/analyzerUtils';
import { StatisticsToolbar } from '../StatisticsToolbar';
import { Glyph } from '../../../../ui/Glyph.jsx';
import { Ruler } from '../../../../ui/Ruler.jsx';
import { EmptyState, InlineNotice } from '../../../../ui/States.jsx';
import { SummaryCards } from '../SummaryCards';
import { normalizeStatisticsSourceSelection } from '../../utils/statisticsRoute';
import {
  getInitialProfileName,
  getStatisticsSelectionHint,
  isStatisticsHotkeyBlockedTarget,
  getStatisticsFallbackSource,
  normalizeStatisticsDetailSection,
} from './helpers';
import {
  useStatisticsMetadataState,
  useStatisticsSelectionModel,
  useStatisticsSelectionSync,
  useStatisticsRunExecution,
  useStatisticsResultViewState,
} from './hooks';
import { StatisticsDetailSectionPanel } from './StatisticsDetailSection';

export function StatisticsView({ initialContext }) {
  const { t } = useLingui();
  const apiService = useContext(ApiServiceContext);
  const initialProfileName = getInitialProfileName(initialContext);

  const [shotSource, setShotSource] = useState(() =>
    normalizeStatisticsSourceSelection(
      initialContext?.shotSource || initialContext?.source,
      'gaggimate',
    ),
  );
  const [profileSource, setProfileSource] = useState(() =>
    normalizeStatisticsSourceSelection(
      initialContext?.profileSource || initialContext?.source,
      'gaggimate',
    ),
  );

  const [mode, setMode] = useState(() => (initialProfileName ? 'profile' : 'all'));

  const [selectedProfileNames, setSelectedProfileNames] = useState(() =>
    initialProfileName ? [initialProfileName] : [],
  );
  const [selectedShotKeys, setSelectedShotKeys] = useState([]);
  const [query, setQuery] = useState('');
  const [dateFromLocal, setDateFromLocal] = useState('');
  const [dateToLocal, setDateToLocal] = useState('');
  const [dateBasisMode, setDateBasisMode] = useState('auto');

  const [loading, setLoading] = useState(false);
  const [progress, setProgress] = useState({ current: 0, total: 0 });
  const [result, setResult] = useState(null);
  const [error, setError] = useState(null);
  const [runRequest, setRunRequest] = useState(null);
  const [preparingRun, setPreparingRun] = useState(false);
  const [statisticsDetailSection, setStatisticsDetailSection] = useState(
    () => normalizeStatisticsDetailSection(initialContext?.preferredDetailSection) || 'metrics',
  );
  const [compareTargetDisplayMode, setCompareTargetDisplayMode] = useState(() =>
    normalizeCompareTargetDisplayMode(
      loadFromStorage(ANALYZER_DB_KEYS.COMPARE_TARGET_DISPLAY_MODE),
    ),
  );
  const [pinnedProfiles, setPinnedProfiles] = useState(() => getPinnedProfiles());
  const [pinnedShotsByProfile, setPinnedShotsByProfile] = useState(() => getPinnedShotsByProfile());

  const analyzeLoadIdRef = useRef(0);
  const prepareRunIdRef = useRef(0);
  const entriesRef = useRef(null);
  const initializedDetailSectionRunIdRef = useRef(null);

  useEffect(() => {
    saveToStorage(
      ANALYZER_DB_KEYS.COMPARE_TARGET_DISPLAY_MODE,
      normalizeCompareTargetDisplayMode(compareTargetDisplayMode),
    );
  }, [compareTargetDisplayMode]);

  const {
    rawShotCandidates,
    rawProfiles,
    metadataLoading,
    metadataLoaded,
    metadataError,
    rawShotKeyOrder,
    shotKeyToCanonicalProfile,
    availableProfiles,
  } = useStatisticsMetadataState({
    apiService,
    shotSource,
    profileSource,
    initialProfileName,
    setSelectedProfileNames,
    setSelectedShotKeys,
  });

  const handleProfilePinToggle = item => {
    const result = toggleProfilePin(item?.id || item?.primary || item);
    if (!result.changed) return;
    setPinnedProfiles(result.pinnedProfiles);
  };

  const handleShotPinToggle = item => {
    const result = toggleShotPin(item?.id || item?.shotMeta, item?.pinBucketKey || '');
    if (!result.changed) return;
    setPinnedShotsByProfile(result.pinnedShotsByProfile);
  };
  const {
    dateBasisWarningState,
    candidateFilterState,
    hasBaseParseErrors,
    selectionScopeShotKeySet,
    visibleProfileIdSet,
    byProfileEligibleShotKeys,
    byProfileEligibleShotKeySet,
    profileSelectionItems,
    shotSelectionItems,
    displayedProfileSelection,
    dateInputPreviewRange,
    handleProfileSelectionChange,
    handleByProfileShotSelectionChange,
    handleShotSelectionChange,
    handleByShotsProfileSelectionChange,
  } = useStatisticsSelectionModel({
    rawShotCandidates,
    availableProfiles,
    rawShotKeyOrder,
    shotKeyToCanonicalProfile,
    pinnedProfiles,
    pinnedShotsByProfile,
    mode,
    selectedProfileNames,
    setSelectedProfileNames,
    selectedShotKeys,
    setSelectedShotKeys,
    query,
    dateFromLocal,
    dateToLocal,
    dateBasisMode,
  });

  useStatisticsSelectionSync({
    mode,
    metadataLoaded,
    hasBaseParseErrors,
    visibleProfileIdSet,
    shotSource,
    profileSource,
    selectedProfileNames,
    byProfileEligibleShotKeys,
    byProfileEligibleShotKeySet,
    selectionScopeShotKeySet,
    setSelectedProfileNames,
    setSelectedShotKeys,
  });

  useStatisticsRunExecution({
    runRequest,
    analyzeLoadIdRef,
    entriesRef,
    setLoading,
    setError,
    setResult,
    setProgress,
  });

  const isSelectionMissing =
    (mode === 'profile' && selectedProfileNames.length === 0) ||
    (mode === 'shots' && selectedShotKeys.length === 0);
  const selectionHint = getStatisticsSelectionHint({
    mode,
    selectedProfileNames,
    selectedShotKeys,
  });
  const canRunStatistics =
    !loading &&
    !preparingRun &&
    !metadataLoading &&
    !metadataError &&
    candidateFilterState.parseErrors.length === 0 &&
    !isSelectionMissing;

  const handleGo = useCallback(
    ({ preferredDetailSection = null } = {}) => {
      if (!canRunStatistics) {
        return;
      }

      const prepareRunId = ++prepareRunIdRef.current;
      const nextRunId = `${Date.now()}-${prepareRunId}`;
      const fallbackSource = getStatisticsFallbackSource(profileSource);
      const shotSnapshot = [...candidateFilterState.filteredShots];
      const profileSnapshot = [...rawProfiles];
      const orderedShotKeysSnapshot = [...selectedShotKeys];
      setPreparingRun(true);

      async function prepareRunRequest() {
        try {
          let fallbackProfiles = [];
          if (fallbackSource) {
            try {
              fallbackProfiles = await libraryService.getAllProfiles(fallbackSource);
            } catch {
              fallbackProfiles = [];
            }
          }

          if (prepareRunIdRef.current !== prepareRunId) return;

          setRunRequest({
            id: nextRunId,
            shots: shotSnapshot,
            profiles: profileSnapshot,
            fallbackProfiles: Array.isArray(fallbackProfiles) ? fallbackProfiles : [],
            orderedShotKeys: orderedShotKeysSnapshot,
            dateBasisMode,
            mode,
            preferredDetailSection:
              normalizeStatisticsDetailSection(preferredDetailSection) || null,
          });
        } finally {
          if (prepareRunIdRef.current === prepareRunId) {
            setPreparingRun(false);
          }
        }
      }

      prepareRunRequest();
    },
    [
      canRunStatistics,
      profileSource,
      candidateFilterState.filteredShots,
      rawProfiles,
      selectedShotKeys,
      dateBasisMode,
      mode,
    ],
  );

  useEffect(() => {
    const handleKeyDown = event => {
      if (event.defaultPrevented || event.repeat) return;
      if (event.metaKey || event.ctrlKey || event.altKey) return;
      if (isStatisticsHotkeyBlockedTarget(event.target)) return;

      const key = String(event.key || '').toLowerCase();
      if (key === 'enter') {
        event.preventDefault();
        handleGo();
        return;
      }

      if (key === 'c') {
        event.preventDefault();
        handleGo({ preferredDetailSection: 'compare' });
      }
    };

    document.addEventListener('keydown', handleKeyDown);
    return () => document.removeEventListener('keydown', handleKeyDown);
  }, [handleGo]);

  const handleClearFilters = () => {
    setSelectedProfileNames([]);
    setSelectedShotKeys([]);
    setDateFromLocal('');
    setDateToLocal('');
    setQuery('');
    setDateBasisMode('auto');
  };

  const {
    hasProfileGroupStatistics,
    hasPhaseStatistics,
    hasMetricStatistics,
    hasTrendStatistics,
    resolvedStatisticsDetailSection,
    statisticsCompareEntries,
    shouldHidePhaseExitReasons,
    builtShotCount,
    builtProfileCount,
    builtDateRange,
    shouldShowEmptyStatisticsState,
  } = useStatisticsResultViewState({
    result,
    runRequest,
    statisticsDetailSection,
    setStatisticsDetailSection,
    initializedDetailSectionRunIdRef,
    entriesRef,
    preparingRun,
    loading,
    error,
    metadataError,
  });

  const statisticsDetailSectionPanel = (
    <StatisticsDetailSectionPanel
      chartRunKey={runRequest?.id || 'idle'}
      compareEntries={statisticsCompareEntries}
      compareTargetDisplayMode={compareTargetDisplayMode}
      onCompareTargetDisplayModeChange={setCompareTargetDisplayMode}
      hasMetricStatistics={hasMetricStatistics}
      hasTrendStatistics={hasTrendStatistics}
      hasPhaseStatistics={hasPhaseStatistics}
      hasProfileGroupStatistics={hasProfileGroupStatistics}
      resolvedStatisticsDetailSection={resolvedStatisticsDetailSection}
      result={result}
      setStatisticsDetailSection={setStatisticsDetailSection}
      hidePhaseExitReasons={shouldHidePhaseExitReasons}
    />
  );

  const progressCurrent = progress.current;
  const progressTotal = progress.total;

  return (
    <div
      className={`statistics-page ${shouldShowEmptyStatisticsState ? 'space-y-6' : 'space-y-10'}`}
    >
      <div className='relative z-[80]' data-statistics-toolbar-shell>
        <div className='px-1.5 py-1.5 sm:px-2 sm:py-2'>
          <StatisticsToolbar
            shotSource={shotSource}
            onShotSourceChange={setShotSource}
            profileSource={profileSource}
            onProfileSourceChange={setProfileSource}
            mode={mode}
            onModeChange={setMode}
            onGo={handleGo}
            startLoading={preparingRun}
            loading={loading}
            metadataLoading={metadataLoading}
            canGo={canRunStatistics}
            profileSelectionItems={profileSelectionItems}
            selectedProfileNames={displayedProfileSelection}
            onSelectedProfileNamesChange={
              mode === 'shots' ? handleByShotsProfileSelectionChange : handleProfileSelectionChange
            }
            onProfilePinToggle={handleProfilePinToggle}
            shotSelectionItems={shotSelectionItems}
            selectedShotKeys={selectedShotKeys}
            onSelectedShotKeysChange={
              mode === 'profile' ? handleByProfileShotSelectionChange : handleShotSelectionChange
            }
            onShotPinToggle={handleShotPinToggle}
            query={query}
            onQueryChange={setQuery}
            dateFromLocal={dateFromLocal}
            dateFromPreviewLocal={dateInputPreviewRange.fromLocal}
            onDateFromChange={setDateFromLocal}
            dateToLocal={dateToLocal}
            dateToPreviewLocal={dateInputPreviewRange.toLocal}
            onDateToChange={setDateToLocal}
            dateBasisMode={dateBasisMode}
            onDateBasisModeChange={setDateBasisMode}
            showDateBasisWarning={dateBasisWarningState.showDateBasisWarning}
            dateBasisWarningMessage={dateBasisWarningState.dateBasisWarningMessage}
            candidateCount={metadataLoading ? null : candidateFilterState.count}
            parseErrors={candidateFilterState.parseErrors}
            parseWarnings={candidateFilterState.parseWarnings}
            onClearFilters={handleClearFilters}
            metadataError={metadataError}
            selectionHint={selectionHint}
            hasBuiltStatistics={Boolean(result)}
            builtShotCount={builtShotCount}
            builtProfileCount={builtProfileCount}
            builtDateRangeStartMs={builtDateRange.startMs}
            builtDateRangeEndMs={builtDateRange.endMs}
          />
        </div>
      </div>

      {loading && (
        <div className='flex flex-col items-center gap-3 py-6 text-center' role='status'>
          <p className='text-small text-latte'>
            {progress.total > 0
              ? t`Analyzing shot ${progressCurrent} of ${progressTotal}...`
              : t`Preparing statistics...`}
          </p>
          <Ruler
            value={progress.total > 0 ? progress.current / progress.total : 0}
            width={280}
            target={false}
            ariaLabel={t`Preparing statistics...`}
          />
        </div>
      )}

      {error && (
        <InlineNotice tone='error' className='justify-center text-center'>
          {error}
        </InlineNotice>
      )}

      {!error && metadataError && (
        <InlineNotice tone='warning' className='justify-center text-center'>
          {metadataError}
        </InlineNotice>
      )}

      {!loading && result && (
        <div className='space-y-5'>
          <SummaryCards summary={result.summary} />

          {statisticsDetailSectionPanel}

          {result.summary.totalShots === 0 && (
            <p className='text-small text-latte py-8 text-center'>
              <Trans>No shots found for the selected filters.</Trans>
            </p>
          )}
        </div>
      )}

      {shouldShowEmptyStatisticsState && (
        <div className='flex flex-col items-center text-center'>
          <EmptyState title={t`No statistics yet`}>
            <Trans>
              Press <Glyph name='play' size={16} className='text-cream inline-block align-[-2px]' />{' '}
              to build a statistic.
            </Trans>
          </EmptyState>
          {/* The keys stay for screen readers and in the titles; no key boxes on the page. */}
          <ul className='sr-only'>
            <li className='flex items-center gap-2'>
              <kbd>
                <Trans context='keyboard key'>Enter</Trans>
              </kbd>
              <Trans context='keyboard shortcut action'>Build</Trans>
            </li>
            <li className='flex items-center gap-2'>
              <kbd>C</kbd>
              <Trans>Build and show Shot Charts</Trans>
            </li>
          </ul>
        </div>
      )}
    </div>
  );
}
