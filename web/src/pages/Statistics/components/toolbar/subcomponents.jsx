import { FontAwesomeIcon } from '@fortawesome/react-fontawesome';
import { faPlus } from '@fortawesome/free-solid-svg-icons/faPlus';
import { Glyph } from '../../../../ui/Glyph.jsx';
// Render-only sub-components for StatisticsToolbar: dropdown trigger buttons, profile/shot menu items, and search help trigger
import { SourceMarker } from '../../../ShotAnalyzer/components/SourceMarker';
import { StatisticsSearchHelp } from '../StatisticsSearchHelp';
import { StatisticsMultiSelectDropdown } from '../StatisticsMultiSelectDropdown';
import {
  STATISTICS_DROPDOWN_PANEL_SURFACE_CLASS,
  STATISTICS_DROPDOWN_PANEL_SURFACE_STYLE,
} from '../statisticsDropdownSurface';
import {
  SOURCE_OPTIONS,
  MODE_OPTIONS,
  DATE_BASIS_OPTIONS,
  STATISTICS_TOP_ROW_CONTROL_HEIGHT_CLASS,
  SEGMENT_GROUP_CLASS,
  WARNING_ORANGE_TEXT_STYLE,
  WARNING_ORANGE_TEXT_MUTED_STYLE,
} from './constants';
import { getMenuItemClasses, getSegmentButtonClasses, getDateBasisOptionTitle } from './helpers';
import { Trans, useLingui } from '@lingui/react/macro';
import { i18n } from '../../../../i18n.js';

const STATISTICS_DROPDOWN_PANEL_CLASSES = `dropdown-content mt-2 ${STATISTICS_DROPDOWN_PANEL_SURFACE_CLASS}`;

// Where the shots and profiles come from, as dots: a cream dot for the machine, a hairline ring for
// this browser, both for both (the menu says it in words).
function SourceDot({ source }) {
  const machine = source === 'gaggimate';
  return (
    <span
      aria-hidden='true'
      className={`inline-block h-[7px] w-[7px] shrink-0 rounded-full ${machine ? 'bg-cream' : 'border-cream border'}`}
    />
  );
}

function renderCompactSourceSummary(option) {
  if (!option) return null;
  if (option.value === 'both') {
    return (
      <span className='inline-flex items-center gap-0.5'>
        <SourceDot source='gaggimate' />
        <SourceDot source='browser' />
      </span>
    );
  }

  return <SourceDot source={option.value} />;
}

function renderCombinedSourceSummary({ shotOption, profileOption }) {
  return (
    <span className='inline-flex min-w-0 items-center gap-1.5'>
      <span className='inline-flex min-w-0 items-center gap-1.5'>
        {renderCompactSourceSummary(shotOption)}
        <span className='min-w-0 truncate font-normal'>
          <Trans>Shots</Trans>
        </span>
      </span>
      <span className='text-latte shrink-0'>·</span>
      <span className='inline-flex min-w-0 items-center gap-1.5'>
        {renderCompactSourceSummary(profileOption)}
        <span className='min-w-0 truncate font-normal'>
          <Trans>Profiles</Trans>
        </span>
      </span>
    </span>
  );
}

function renderSourceOptionContent(option) {
  if (!option) return null;
  if (option.value === 'both') {
    return <span>{i18n._(option.label)}</span>;
  }

  return (
    <span className='inline-flex items-center gap-2'>
      <SourceMarker source={option.value} variant='compact' />
      <span>{i18n._(option.label)}</span>
    </span>
  );
}

export function ToolbarBusyOverlay({ visible }) {
  if (!visible) return null;

  return (
    <div className='pointer-events-none absolute inset-0 z-30 flex items-center justify-center'>
      <span className='loading loading-spinner loading-md text-latte' />
    </div>
  );
}

export function CollapsedToolbarStrip({
  collapsedShotCountLabel,
  collapsedProfileCountLabel,
  collapsedDateRangeText,
  onExpand,
}) {
  const { t } = useLingui();
  return (
    <button
      type='button'
      onClick={onExpand}
      className='text-latte hover:bg-glass-soft hover:text-cream -mx-1.5 -my-1.5 flex h-6 min-h-0 w-[calc(100%+0.75rem)] cursor-pointer items-center rounded-lg bg-transparent px-2 text-[13px] font-normal transition-colors duration-150 sm:-mx-2 sm:-my-2 sm:w-[calc(100%+1rem)]'
      aria-label={t`Expand statistics toolbar`}
      title={t`Expand statistics toolbar`}
    >
      <div className='flex h-6 w-full min-w-0 items-center gap-2 px-2'>
        <div className='flex min-w-0 flex-1 items-center justify-center gap-2 overflow-hidden text-center'>
          <span className='shrink-0'>{collapsedShotCountLabel}</span>
          <span className='text-latte shrink-0' aria-hidden='true'>
            ·
          </span>
          <span className='shrink-0'>{collapsedProfileCountLabel}</span>
          <span className='text-latte shrink-0' aria-hidden='true'>
            ·
          </span>
          <span className='min-w-0 truncate'>{collapsedDateRangeText}</span>
        </div>
        <span className='text-latte inline-flex h-4 w-4 shrink-0 items-center justify-center text-[13px]'>
          <FontAwesomeIcon icon={faPlus} />
        </span>
      </div>
    </button>
  );
}

export function ModeSelectionDropdown({
  mode,
  onModeChange,
  isBusy,
  modeTriggerClasses,
  currentModeOption,
  toolbarControlClass,
  busyDropdownClass,
}) {
  const { t } = useLingui();
  return (
    <details
      className={`dropdown max-w-full ${toolbarControlClass} ${busyDropdownClass}`.trim()}
      data-close-on-outside
    >
      <summary
        className={modeTriggerClasses}
        aria-label={t`Select statistics mode`}
        title={t`Select statistics mode`}
      >
        <span className='truncate'>{i18n._(currentModeOption.label)}</span>
        <Glyph name='chevD' size={16} className='text-latte shrink-0' />
      </summary>

      <div
        className={`${STATISTICS_DROPDOWN_PANEL_CLASSES} w-40 p-1.5`}
        style={STATISTICS_DROPDOWN_PANEL_SURFACE_STYLE}
      >
        <div className='grid gap-1'>
          {MODE_OPTIONS.map(opt => (
            <button
              key={opt.value}
              type='button'
              className={`flex h-9 min-h-0 items-center justify-between rounded-lg px-3 text-[13px] font-normal transition-colors ${getMenuItemClasses({ tone: 'primary', isActive: mode === opt.value })}`}
              onClick={e => {
                onModeChange(opt.value);
                closeParentDetails(e.currentTarget);
              }}
              disabled={isBusy}
            >
              <span>{i18n._(opt.label)}</span>
              {mode === opt.value && (
                <span className='text-[13px] opacity-70'>
                  <Trans context='selected menu item'>Active</Trans>
                </span>
              )}
            </button>
          ))}
        </div>
      </div>
    </details>
  );
}

function closeParentDetails(target) {
  const details = target.closest('details');
  if (details) details.open = false;
}

export function SelectionDropdowns({
  mode,
  profileSelectionItems,
  selectedProfileNames,
  onSelectedProfileNamesChange,
  onProfilePinToggle,
  shotSelectionItems,
  selectedShotKeys,
  onSelectedShotKeysChange,
  onShotPinToggle,
  isBusy,
  toolbarControlClass,
}) {
  const { t } = useLingui();
  const profileDropdown = (
    <StatisticsMultiSelectDropdown
      label={t`Profiles`}
      itemLabel={t`profile`}
      items={profileSelectionItems}
      selectedIds={selectedProfileNames}
      onChange={onSelectedProfileNamesChange}
      onTogglePin={onProfilePinToggle}
      disabled={isBusy}
      accentTone='primary'
      emptyText={t`Select Profiles...`}
      triggerClassName={STATISTICS_TOP_ROW_CONTROL_HEIGHT_CLASS}
      rootClassName={toolbarControlClass}
    />
  );
  const shotDropdown = (
    <StatisticsMultiSelectDropdown
      label={t`Shots`}
      itemLabel={t`shot`}
      items={shotSelectionItems}
      selectedIds={selectedShotKeys}
      onChange={onSelectedShotKeysChange}
      onTogglePin={onShotPinToggle}
      disabled={isBusy}
      accentTone='primary'
      emptyText={t`Select Shots...`}
      triggerClassName={STATISTICS_TOP_ROW_CONTROL_HEIGHT_CLASS}
      rootClassName={toolbarControlClass}
    />
  );

  if (mode === 'profile') {
    return (
      <>
        {profileDropdown}
        {shotDropdown}
      </>
    );
  }

  if (mode === 'shots') {
    return (
      <>
        {shotDropdown}
        {profileDropdown}
      </>
    );
  }

  return null;
}

export function SourceSelectionDropdown({
  sourceTriggerClasses,
  currentShotSourceOption,
  currentProfileSourceOption,
  shotSource,
  onShotSourceChange,
  profileSource,
  onProfileSourceChange,
  isBusy,
  toolbarControlClass,
  busyDropdownClass,
}) {
  const { t } = useLingui();
  const sourceGroups = [
    {
      key: 'shots',
      label: t`Shots`,
      value: shotSource,
      onChange: onShotSourceChange,
    },
    {
      key: 'profiles',
      label: t`Profiles`,
      value: profileSource,
      onChange: onProfileSourceChange,
    },
  ];

  return (
    <details
      className={`dropdown max-w-full ${toolbarControlClass} ${busyDropdownClass}`.trim()}
      data-close-on-outside
    >
      <summary
        className={sourceTriggerClasses}
        aria-label={t`Select shot and profile sources`}
        title={t`Select shot and profile sources`}
      >
        <span className='min-w-0 flex-1 truncate text-left'>
          {renderCombinedSourceSummary({
            shotOption: currentShotSourceOption,
            profileOption: currentProfileSourceOption,
          })}
        </span>
        <Glyph name='chevD' size={16} className='text-latte shrink-0' />
      </summary>

      <div
        className={`${STATISTICS_DROPDOWN_PANEL_CLASSES} w-[min(92vw,18rem)] p-2`}
        style={STATISTICS_DROPDOWN_PANEL_SURFACE_STYLE}
      >
        <div className='grid gap-2'>
          {sourceGroups.map(group => (
            <div key={group.key} className='grid gap-1.5'>
              <div className='text-latte px-1 text-[13px] font-normal'>{group.label}</div>
              <div className='grid grid-cols-3 gap-1'>
                {SOURCE_OPTIONS.map(opt => (
                  <button
                    key={`${group.key}-${opt.value}`}
                    type='button'
                    className={`flex h-9 min-h-0 items-center justify-center rounded-lg px-2 text-[13px] font-normal transition-colors ${getMenuItemClasses({ tone: 'neutral', isActive: group.value === opt.value })}`}
                    onClick={() => {
                      group.onChange(opt.value);
                    }}
                    disabled={isBusy}
                  >
                    {renderSourceOptionContent(opt)}
                  </button>
                ))}
              </div>
            </div>
          ))}
        </div>
      </div>
    </details>
  );
}

export function DateRangeDropdown({
  dateTriggerClasses,
  showDateRangeLabelInTrigger,
  dateRangeDisplay,
  dateFromLocal,
  onDateFromChange,
  dateToLocal,
  onDateToChange,
  isBusy,
  compactNeutralButtonClasses,
  toolbarControlClass,
  busyDropdownClass,
}) {
  const { t } = useLingui();
  const dateModeText = dateRangeDisplay.isAuto
    ? t`Using auto range from current shot selection.`
    : t`Manual date filter is active.`;

  return (
    // The full range on its own centred line: never cut to "04.12…".
    <details
      className={`dropdown dropdown-center flex basis-full justify-center ${toolbarControlClass} ${busyDropdownClass}`.trim()}
      data-close-on-outside
    >
      <summary
        className={dateTriggerClasses}
        aria-label={t`Edit date range filter`}
        title={t`Edit date range filter`}
      >
        {showDateRangeLabelInTrigger && (
          <>
            <span className='shrink-0 font-normal'>{dateRangeDisplay.label}</span>
            <span className='text-latte shrink-0'>·</span>
          </>
        )}
        <span className='whitespace-nowrap'>
          {dateRangeDisplay.fromText || t`No dates`}
          {dateRangeDisplay.toText && (
            <>
              <span className='text-latte mx-1.5' aria-hidden='true'>
                →
              </span>
              <span className='sr-only'> </span>
              {dateRangeDisplay.toText}
            </>
          )}
        </span>
        <Glyph name='chevD' size={16} className='text-latte shrink-0' />
      </summary>

      <div
        className={`${STATISTICS_DROPDOWN_PANEL_CLASSES} w-[min(92vw,26rem)] p-3`}
        style={STATISTICS_DROPDOWN_PANEL_SURFACE_STYLE}
      >
        <div className='grid gap-2'>
          <label className='text-latte flex items-center gap-2 text-[13px] font-normal'>
            <span className='w-10 shrink-0'>
              <Trans context='date range start'>From</Trans>
            </span>
            <input
              type='date'
              value={dateFromLocal}
              onInput={e => onDateFromChange(e.target.value)}
              className='analyzer-statistics-datetime input input-bordered border-hair bg-glass-soft h-9 min-h-0 w-full text-[13px]'
              disabled={isBusy}
              aria-label={t`Start date`}
              title={t`Start date`}
            />
          </label>

          <label className='text-latte flex items-center gap-2 text-[13px] font-normal'>
            <span className='w-10 shrink-0'>
              <Trans context='date range end'>To</Trans>
            </span>
            <input
              type='date'
              value={dateToLocal}
              onInput={e => onDateToChange(e.target.value)}
              className='analyzer-statistics-datetime input input-bordered border-hair bg-glass-soft h-9 min-h-0 w-full text-[13px]'
              disabled={isBusy}
              aria-label={t`End date`}
              title={t`End date`}
            />
          </label>
        </div>

        <div className='mt-3 flex items-center justify-between gap-2'>
          <div className='text-latte text-[13px]'>{dateModeText}</div>
          <button
            type='button'
            onClick={() => {
              onDateFromChange('');
              onDateToChange('');
            }}
            disabled={isBusy || (!dateFromLocal && !dateToLocal)}
            className={compactNeutralButtonClasses}
            title={t`Clear date filter`}
          >
            <Trans>Clear Date Filter</Trans>
          </button>
        </div>
      </div>
    </details>
  );
}

export function AdvancedSearchControls({
  showAdvancedSearch,
  setShowAdvancedSearch,
  setShowDslSelectionPreview,
  dslInputRef,
  query,
  onQueryChange,
  isBusy,
  compactNeutralButtonClasses,
  activeCompactNeutralButtonClasses,
  toolbarControlClass,
}) {
  const { t } = useLingui();
  const searchLayoutClass = showAdvancedSearch
    ? 'basis-full flex-wrap justify-center md:flex-1 md:basis-auto md:flex-nowrap'
    : '';

  return (
    <div
      className={`flex min-w-0 items-center justify-center gap-2 ${searchLayoutClass} ${toolbarControlClass}`.trim()}
    >
      {showAdvancedSearch && (
        <div
          ref={dslInputRef}
          className={`min-w-0 basis-full md:max-w-[38rem] md:min-w-[16rem] md:flex-1 ${toolbarControlClass}`.trim()}
        >
          <input
            type='text'
            value={query}
            onInput={e => {
              setShowDslSelectionPreview(!!String(e.target.value || '').trim());
              onQueryChange(e.target.value);
            }}
            onFocus={() => setShowDslSelectionPreview(true)}
            onClick={() => setShowDslSelectionPreview(true)}
            placeholder='name:"325"; profile:3_0_25; date:>h-7d;'
            className='input input-bordered border-hair bg-glass-soft h-9 min-h-0 w-full text-[13px]'
            disabled={isBusy}
          />
        </div>
      )}

      {showAdvancedSearch && (
        <div className={toolbarControlClass}>
          <StatisticsSearchHelp />
        </div>
      )}

      <label
        title={t`Toggle advanced search`}
        className={`${showAdvancedSearch ? activeCompactNeutralButtonClasses : compactNeutralButtonClasses} gap-2 ${isBusy ? 'pointer-events-none opacity-40' : ''} ${toolbarControlClass}`.trim()}
      >
        <input
          type='checkbox'
          checked={showAdvancedSearch}
          disabled={isBusy}
          aria-label={t`Toggle advanced search`}
          className='toggle toggle-primary toggle-xs'
          onChange={event => {
            const next = event.currentTarget.checked;
            setShowAdvancedSearch(next);
            if (!next) setShowDslSelectionPreview(false);
          }}
        />
        <span>
          <Trans>Advanced</Trans>
        </span>
      </label>
    </div>
  );
}

export function ExpandedToolbarControls({
  useBlankCollapseLayer,
  toolbarPassiveLayerClass,
  toolbarControlClass,
  busyDropdownClass,
  setIsCollapsedStripExpanded,
  mode,
  onModeChange,
  isBusy,
  modeTriggerClasses,
  currentModeOption,
  profileSelectionItems,
  selectedProfileNames,
  onSelectedProfileNamesChange,
  onProfilePinToggle,
  shotSelectionItems,
  selectedShotKeys,
  onSelectedShotKeysChange,
  onShotPinToggle,
  onClearFilters,
  resetButtonClasses,
  resetAriaCount,
  candidateLabel,
  onGo,
  canExecute,
  runButtonClasses,
  setShowDslSelectionPreview,
  sourceTriggerClasses,
  currentShotSourceOption,
  currentProfileSourceOption,
  shotSource,
  onShotSourceChange,
  profileSource,
  onProfileSourceChange,
  dateTriggerClasses,
  hasDateFilter,
  showDateRangeLabelInTrigger,
  dateRangeDisplay,
  dateFromLocal,
  onDateFromChange,
  dateToLocal,
  onDateToChange,
  compactNeutralButtonClasses,
  showAdvancedSearch,
  setShowAdvancedSearch,
  dslInputRef,
  query,
  onQueryChange,
  activeCompactNeutralButtonClasses,
}) {
  const { t } = useLingui();
  return (
    <div className={`relative z-10 flex flex-col gap-1.5 ${toolbarPassiveLayerClass}`}>
      {useBlankCollapseLayer ? (
        <button
          type='button'
          className='pointer-events-auto absolute inset-0 z-0 rounded-xl bg-transparent'
          onClick={() => setIsCollapsedStripExpanded(false)}
          tabIndex={-1}
          aria-label={t`Collapse statistics toolbar`}
          title={t`Collapse statistics toolbar`}
        />
      ) : null}

      <div
        className={`relative z-20 flex w-full min-w-0 flex-wrap items-center justify-center gap-x-3 gap-y-2 ${toolbarPassiveLayerClass}`.trim()}
      >
        <ModeSelectionDropdown
          mode={mode}
          onModeChange={onModeChange}
          isBusy={isBusy}
          modeTriggerClasses={modeTriggerClasses}
          currentModeOption={currentModeOption}
          toolbarControlClass={toolbarControlClass}
          busyDropdownClass={busyDropdownClass}
        />

        <SelectionDropdowns
          mode={mode}
          profileSelectionItems={profileSelectionItems}
          selectedProfileNames={selectedProfileNames}
          onSelectedProfileNamesChange={onSelectedProfileNamesChange}
          onProfilePinToggle={onProfilePinToggle}
          shotSelectionItems={shotSelectionItems}
          selectedShotKeys={selectedShotKeys}
          onSelectedShotKeysChange={onSelectedShotKeysChange}
          onShotPinToggle={onShotPinToggle}
          isBusy={isBusy}
          toolbarControlClass={toolbarControlClass}
        />

        <div className={`flex items-center gap-3 ${toolbarControlClass}`.trim()}>
          <button
            type='button'
            onClick={onClearFilters}
            className={`${resetButtonClasses} ${toolbarControlClass}`.trim()}
            disabled={isBusy}
            aria-label={t`Clear filters and selections (${resetAriaCount})`}
            title={t`Clear filters and selections (${resetAriaCount})`}
          >
            <Glyph name='restart' size={20} />
            <span className='text-[13px] leading-none font-normal tabular-nums'>
              {candidateLabel}
            </span>
          </button>

          <button
            type='button'
            onClick={() => {
              setShowDslSelectionPreview(false);
              onGo();
            }}
            disabled={!canExecute}
            className={`${runButtonClasses} ${toolbarControlClass}`.trim()}
            aria-label={t`Play statistics`}
            title={t`Play statistics`}
          >
            <Glyph name='play' size={22} strokeWidth={2} />
          </button>
        </div>
      </div>

      <div
        className={`relative z-10 flex w-full min-w-0 flex-wrap items-center justify-center gap-x-3 gap-y-1 pt-0.5 ${toolbarPassiveLayerClass}`.trim()}
      >
        <SourceSelectionDropdown
          sourceTriggerClasses={sourceTriggerClasses}
          currentShotSourceOption={currentShotSourceOption}
          currentProfileSourceOption={currentProfileSourceOption}
          shotSource={shotSource}
          onShotSourceChange={onShotSourceChange}
          profileSource={profileSource}
          onProfileSourceChange={onProfileSourceChange}
          isBusy={isBusy}
          toolbarControlClass={toolbarControlClass}
          busyDropdownClass={busyDropdownClass}
        />

        <DateRangeDropdown
          dateTriggerClasses={dateTriggerClasses}
          hasDateFilter={hasDateFilter}
          showDateRangeLabelInTrigger={showDateRangeLabelInTrigger}
          dateRangeDisplay={dateRangeDisplay}
          dateFromLocal={dateFromLocal}
          onDateFromChange={onDateFromChange}
          dateToLocal={dateToLocal}
          onDateToChange={onDateToChange}
          isBusy={isBusy}
          compactNeutralButtonClasses={compactNeutralButtonClasses}
          toolbarControlClass={toolbarControlClass}
          busyDropdownClass={busyDropdownClass}
        />

        <AdvancedSearchControls
          showAdvancedSearch={showAdvancedSearch}
          setShowAdvancedSearch={setShowAdvancedSearch}
          setShowDslSelectionPreview={setShowDslSelectionPreview}
          dslInputRef={dslInputRef}
          query={query}
          onQueryChange={onQueryChange}
          isBusy={isBusy}
          compactNeutralButtonClasses={compactNeutralButtonClasses}
          activeCompactNeutralButtonClasses={activeCompactNeutralButtonClasses}
          toolbarControlClass={toolbarControlClass}
        />
      </div>
    </div>
  );
}

export function DateBasisWarning({
  visible,
  dateBasisWarningMessage,
  dateBasisMode,
  onDateBasisModeChange,
  isBusy,
  toolbarPassiveLayerClass,
  toolbarControlClass,
}) {
  const { t } = useLingui();
  if (!visible) return null;

  return (
    <div
      className={`flex w-full min-w-0 flex-wrap items-center gap-2 rounded-lg border px-2 py-2 ${toolbarPassiveLayerClass}`.trim()}
      style={{
        borderColor: 'color-mix(in srgb, var(--analyzer-warning-orange) 28%, transparent)',
        background: 'color-mix(in srgb, var(--analyzer-warning-orange) 9%, transparent)',
      }}
    >
      <div
        className='min-w-[14rem] flex-1 text-[13px] leading-relaxed'
        style={WARNING_ORANGE_TEXT_MUTED_STYLE}
      >
        <span className='font-normal' style={WARNING_ORANGE_TEXT_STYLE}>
          <Trans>Date Basis:</Trans>
        </span>{' '}
        <span className='text-latte'>
          {dateBasisWarningMessage ||
            t`Some shots have no shot timestamp. Choose how date handling should treat them.`}
        </span>
      </div>
      <div className={`${SEGMENT_GROUP_CLASS} ${toolbarControlClass}`.trim()}>
        {DATE_BASIS_OPTIONS.map(opt => (
          <button
            key={opt.value}
            type='button'
            className={getSegmentButtonClasses({
              isActive: dateBasisMode === opt.value,
              activeTone: opt.value === 'auto' ? 'secondary' : 'neutral',
              compact: true,
            })}
            onClick={() => onDateBasisModeChange(opt.value)}
            disabled={isBusy}
            title={getDateBasisOptionTitle(opt.value)}
          >
            {i18n._(opt.label)}
          </button>
        ))}
      </div>
    </div>
  );
}

export function ToolbarNotice({
  visible,
  noticeMessage,
  noticeTone,
  parseErrors,
  parseWarnings,
  topError,
  toolbarPassiveLayerClass,
}) {
  const { t } = useLingui();
  if (!visible || !noticeMessage) return null;

  const moreErrorCount = parseErrors.length - 1;
  const moreWarningCount = parseWarnings.length - 1;
  const messageClass = noticeTone === 'error' ? 'text-coral font-normal' : 'font-normal';
  const messageStyle = noticeTone === 'error' ? undefined : WARNING_ORANGE_TEXT_STYLE;

  return (
    <div
      className={`flex min-h-5 items-center gap-2 px-1 text-[13px] ${toolbarPassiveLayerClass}`.trim()}
    >
      <span className={messageClass} style={messageStyle}>
        {noticeMessage}
      </span>
      {parseErrors.length > 1 && (
        <span className='text-error/70'>{t`+${moreErrorCount} more`}</span>
      )}
      {topError ? null : (
        <>
          {parseWarnings.length > 1 && (
            <span style={WARNING_ORANGE_TEXT_MUTED_STYLE}>{t`+${moreWarningCount} more`}</span>
          )}
        </>
      )}
    </div>
  );
}

export function SelectionHint({ visible, selectionHint, toolbarPassiveLayerClass }) {
  if (!visible || !selectionHint) return null;

  return (
    <div
      className={`px-1 text-[13px] font-normal ${toolbarPassiveLayerClass}`.trim()}
      style={{ color: 'var(--analyzer-warning-orange)' }}
    >
      {selectionHint}
    </div>
  );
}

export function DslSelectionPreview({
  visible,
  profilePreviewItems,
  shotPreviewItems,
  toolbarPassiveLayerClass,
}) {
  const { t } = useLingui();
  if (!visible) return null;
  const profilePreviewCount = profilePreviewItems.length;
  const shotPreviewCount = shotPreviewItems.length;

  return (
    <div
      className={`bg-glass-soft border-hair flex w-full min-w-0 flex-col gap-3 rounded-lg border p-3 ${toolbarPassiveLayerClass}`.trim()}
    >
      {profilePreviewItems.length > 0 && (
        <div className='min-w-0 space-y-2'>
          <div className='text-secondary text-[13px] font-normal'>
            <Trans>Profiles ({profilePreviewCount})</Trans>
          </div>
          <div className='max-h-24 overflow-auto'>
            <div className='flex flex-wrap gap-1.5'>
              {profilePreviewItems.map(item => (
                <span
                  key={item.id}
                  className='border-secondary/20 bg-secondary/12 text-secondary inline-flex min-h-6 items-center rounded-md border px-2 py-1 text-[13px] font-normal'
                >
                  {item.primary}
                </span>
              ))}
            </div>
          </div>
        </div>
      )}

      {shotPreviewItems.length > 0 && (
        <div className='min-w-0 space-y-2'>
          <div className='text-primary text-[13px] font-normal'>
            <Trans>Shots ({shotPreviewCount})</Trans>
          </div>
          <div className='border-hair bg-glass-soft max-h-40 overflow-auto rounded-md border'>
            <div className='divide-hair divide-y'>
              {shotPreviewItems.map(item => {
                const shotId = item.shotId;
                return (
                  <div key={item.id} className='flex min-w-0 flex-col gap-0.5 px-2.5 py-2'>
                    <div className='text-latte truncate text-[13px] font-normal'>
                      {item.fileStem || item.primary}
                    </div>
                    {(item.shotId || item.secondary) && (
                      <div className='text-latte truncate text-[13px]'>
                        {item.shotId ? t`ID: ${shotId}` : ''}
                        {item.shotId && item.secondary ? ' • ' : ''}
                        {item.secondary || ''}
                      </div>
                    )}
                  </div>
                );
              })}
            </div>
          </div>
        </div>
      )}
    </div>
  );
}
