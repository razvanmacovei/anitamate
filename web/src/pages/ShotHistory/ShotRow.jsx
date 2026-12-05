import { useCallback, useContext, useEffect, useId, useState } from 'preact/hooks';
import { Trans, useLingui } from '@lingui/react/macro';
import { ApiServiceContext } from '../../services/ApiService.js';
import { visualizerService } from '../../services/VisualizerService.js';
import { downloadJson } from '../../utils/download.js';
import { ListRow, Sparkline } from '../../ui/ListRow.jsx';
import { Numeral, Pair } from '../../ui/Numeral.jsx';
import { TextLink } from '../../ui/Controls.jsx';
import { Choice } from '../../ui/Tabs.jsx';
import { Field, Input, TextArea } from '../../ui/Field.jsx';
import { ErrorState, Loading } from '../../ui/States.jsx';
import { useReducedMotion } from '../../ui/useMediaQuery.js';
import { RecorderChart, RecorderLegend } from '../../ui/RecorderChart.jsx';
import ConfirmDeleteModal from './ConfirmDeleteModal.jsx';
import { VisualizerUploadDialog } from './VisualizerUploadDialog.jsx';
import { toExportShot } from './exportShot.js';
import { useShotNotes } from './useShotNotes.js';
import {
  brewedByWeight,
  durationSeconds,
  hasTimestamp,
  peakPressure,
  shotHasWeight,
  sparkPoints,
  temperatureRange,
  toNumber,
  toRecorderPhases,
  toRecorderSamples,
} from './shotView.js';

const NOTES_MAX = 200;
// Number fields without the browser's spin buttons (the figure is typed, not nudged)
const NUMBER_INPUT =
  '[&_input]:[appearance:textfield] [&_input::-webkit-inner-spin-button]:appearance-none [&_input::-webkit-outer-spin-button]:appearance-none';
const EXPAND_MS = 220;

function timeLabel(shot, hour12) {
  if (!hasTimestamp(shot)) return '';
  return new Date(shot.timestamp * 1000).toLocaleTimeString([], {
    hour: '2-digit',
    minute: '2-digit',
    hour12,
  });
}

function dateLabel(shot) {
  if (!hasTimestamp(shot)) return '';
  const d = new Date(shot.timestamp * 1000);
  const sameYear = d.getFullYear() === new Date().getFullYear();
  return d.toLocaleDateString([], {
    day: 'numeric',
    month: 'short',
    year: sameYear ? undefined : 'numeric',
  });
}

function upperFirst(text) {
  return text ? text.charAt(0).toLocaleUpperCase() + text.slice(1) : text;
}

/**
 * One shot in the history (spec 5.5): caption "07:48, Classic 9 bar", figures "28 s  36.4 g" in
 * Fraunces 28 without a separator, an ink sparkline of the pressure trace on the right. A tap
 * expands it in place (grid rows 0fr to 1fr, 220 ms ease-out); only one row is open at a time.
 */
export function ShotRow({
  shot,
  grouped,
  open,
  onToggle,
  hour12,
  desk,
  onLoad,
  onDelete,
  onNotesChanged,
}) {
  const { t } = useLingui();
  const reduced = useReducedMotion();
  const detailId = `shot-${useId()}`;
  const [render, setRender] = useState(open);
  const [shown, setShown] = useState(open);

  useEffect(() => {
    if (open) {
      setRender(true);
      let inner = 0;
      const outer = requestAnimationFrame(() => {
        inner = requestAnimationFrame(() => setShown(true));
      });
      return () => {
        cancelAnimationFrame(outer);
        cancelAnimationFrame(inner);
      };
    }
    setShown(false);
    const timer = setTimeout(() => setRender(false), reduced ? 0 : EXPAND_MS + 20);
    return () => clearTimeout(timer);
  }, [open, reduced]);

  const profile = shot.profile || t`Unknown profile`;
  const time = timeLabel(shot, hour12);
  const when = grouped ? time : [dateLabel(shot), time].filter(Boolean).join(' ');
  const caption = [
    when || t`Shot ${shot.id}`,
    profile,
    shot.rating > 0 ? t`rated ${shot.rating} of 5` : null,
    shot.incomplete ? t`incomplete` : null,
  ]
    .filter(Boolean)
    .join(', ');
  const seconds = durationSeconds(shot);
  const figures = [{ value: seconds, unit: 's' }];
  if (shot.volume > 0) figures.push({ value: shot.volume, decimals: 1, unit: 'g' });

  return (
    <li id={`shot-row-${shot.id}`}>
      <ListRow
        onClick={onToggle}
        aria-expanded={open ? 'true' : 'false'}
        aria-controls={detailId}
        trailing={
          <Sparkline
            points={shot.loaded ? sparkPoints(shot) : []}
            max={12}
            tone='ink'
            label={shot.loaded ? t`Pressure trace` : undefined}
          />
        }
      >
        <span className='text-caption text-roast block truncate'>{caption}</span>
        <Pair separator={false} size={28} className='text-ink mt-1.5 block' items={figures} />
      </ListRow>
      <div
        id={detailId}
        className={`grid transition-[grid-template-rows] ease-out motion-reduce:transition-none ${
          shown ? 'grid-rows-[1fr]' : 'grid-rows-[0fr]'
        }`}
        style={{ transitionDuration: `${EXPAND_MS}ms` }}
      >
        <div className='-mx-2 min-h-0 overflow-hidden px-2'>
          {render && (
            <ShotDetail
              shot={shot}
              desk={desk}
              onLoad={onLoad}
              onDelete={onDelete}
              onNotesChanged={onNotesChanged}
            />
          )}
        </div>
      </div>
    </li>
  );
}

const DEFAULT_SHOW = { pressure: true, weight: true, temperature: true, flow: false };

function ShotDetail({ shot, desk, onLoad, onDelete, onNotesChanged }) {
  const { t } = useLingui();
  const apiService = useContext(ApiServiceContext);
  const [show, setShow] = useState(DEFAULT_SHOW);
  const [details, setDetails] = useState(false);
  const [uploadOpen, setUploadOpen] = useState(false);
  const [uploading, setUploading] = useState(false);
  const [uploaded, setUploaded] = useState(false);
  const [confirmDelete, setConfirmDelete] = useState(false);

  useEffect(() => {
    if (!shot.loaded) onLoad(shot.id);
    // Load once when the row opens; a retry goes through the error state below
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, [shot.id]);

  const { notes, update, flush, status } = useShotNotes(shot, apiService, {
    onSaved: onNotesChanged,
  });

  const onExport = useCallback(() => {
    if (!shot.loaded) return;
    // Fire-and-forget: downloadJson logs its own failures and never rejects
    void downloadJson(toExportShot(shot, notes), `shot-${shot.id}.json`);
  }, [shot, notes]);

  const handleUpload = useCallback(
    async (username, password) => {
      setUploading(true);
      try {
        if (!visualizerService.validateShot(shot)) {
          throw new Error(t`Shot data is invalid or incomplete`);
        }
        let profileData = null;
        if (shot.profileId && apiService) {
          try {
            const profileResponse = await apiService.request({
              tp: 'req:profiles:load',
              id: shot.profileId,
            });
            if (profileResponse.profile) profileData = profileResponse.profile;
          } catch (error) {
            console.warn('Failed to fetch profile data:', error);
          }
        }
        await visualizerService.uploadShot({ ...shot, notes }, username, password, profileData);
        setUploaded(true);
      } catch (error) {
        console.error('Upload failed:', error);
        throw error; // The dialog shows the message and stays open
      } finally {
        setUploading(false);
      }
    },
    [shot, notes, apiService, t],
  );

  const canUpload = visualizerService.validateShot(shot);
  const hasWeight = shotHasWeight(shot);
  const visible = { ...show, weight: show.weight && hasWeight };
  const range = temperatureRange(shot);
  const byWeight = brewedByWeight(shot);

  const dose = toNumber(notes?.doseIn);
  const ratio = toNumber(notes?.ratio);
  const peak = peakPressure(shot);
  const summary = [];
  if (dose) {
    summary.push(
      <Trans key='dose'>
        From <Numeral value={dose} decimals={1} unit='g' className='text-ink text-[22px]' />
      </Trans>,
    );
  }
  if (ratio) summary.push(t`ratio 1 : ${ratio.toFixed(1)}`);
  if (peak) summary.push(t`peak ${peak.toFixed(1)} bar`);

  const meta = [
    t`Shot ${shot.id}`,
    byWeight === true ? t`brewed by weight` : byWeight === false ? t`brewed by time` : null,
    uploaded ? t`uploaded to Visualizer` : null,
  ]
    .filter(Boolean)
    .join(', ');

  const statusText = {
    saving: t`Saving`,
    saved: t`Saved`,
    error: t`The notes could not be saved`,
  }[status];

  return (
    <div className='pt-2 pb-8'>
      {shot.loadError ? (
        <ErrorState
          title={t`The shot could not be loaded`}
          action={<TextLink onClick={() => onLoad(shot.id)}>{t`Try again`}</TextLink>}
        >
          {t`Check that the machine is on, then try again.`}
        </ErrorState>
      ) : !shot.loaded ? (
        <Loading>{t`Loading the shot`}</Loading>
      ) : (
        <>
          <RecorderChart
            samples={toRecorderSamples(shot)}
            phases={toRecorderPhases(shot)}
            show={visible}
            temperatureRange={range}
            size={desk ? 'full' : 'compact'}
            height={desk ? 220 : 120}
            className='-mx-1'
          />
          {desk && (
            <RecorderLegend
              show={visible}
              flow
              temperatureRange={range}
              onToggle={key =>
                key === 'weight' && !hasWeight ? null : setShow(s => ({ ...s, [key]: !s[key] }))
              }
              className='mt-3'
            />
          )}
        </>
      )}

      {summary.length > 0 && (
        <p className='text-body text-roast mt-4'>
          {summary.map((part, i) => (
            <span key={i}>
              {i > 0 && ', '}
              {i === 0 && typeof part === 'string' ? upperFirst(part) : part}
            </span>
          ))}
          .
        </p>
      )}

      <div className='mt-4'>
        <TextArea
          aria-label={t`Notes`}
          placeholder={t`Notes on this shot`}
          value={notes?.notes ?? ''}
          maxLength={NOTES_MAX}
          disabled={!notes}
          rows={2}
          className='[field-sizing:content] min-h-[52px]'
          onInput={e => update('notes', e.currentTarget.value)}
          onBlur={flush}
        />
        <div className='mt-2 flex min-h-6 items-baseline justify-between gap-4'>
          <TextLink
            onClick={() => setDetails(v => !v)}
            disabled={!notes}
            aria-expanded={details ? 'true' : 'false'}
          >
            {details ? t`Hide details` : t`Rating and details`}
          </TextLink>
          <span
            className={`text-caption ${status === 'error' ? 'text-rust' : 'text-roast'}`}
            aria-live='polite'
          >
            {statusText}
            {!statusText && (notes?.notes?.length ?? 0) >= NOTES_MAX - 40
              ? t`${notes.notes.length} of ${NOTES_MAX}`
              : null}
          </span>
        </div>
      </div>

      {details && notes && <NotesFields notes={notes} update={update} flush={flush} />}

      <div className='mt-5 flex flex-wrap items-baseline gap-x-8 gap-y-4'>
        <TextLink href={`/analyzer/internal/${shot.id}`}>{t`Open in analyzer`}</TextLink>
        <TextLink onClick={onExport} disabled={!shot.loaded}>
          {t`Export`}
        </TextLink>
        <TextLink onClick={() => setUploadOpen(true)} disabled={!canUpload}>
          {t`Upload to Visualizer`}
        </TextLink>
        <TextLink tone='rust' onClick={() => setConfirmDelete(true)}>
          {t`Delete`}
        </TextLink>
      </div>
      <p className='text-caption text-roast mt-4'>{meta}</p>

      <VisualizerUploadDialog
        open={uploadOpen}
        onClose={() => setUploadOpen(false)}
        onUpload={handleUpload}
        uploading={uploading}
        shotLabel={[shot.profile, dateLabel(shot)].filter(Boolean).join(', ')}
      />
      <ConfirmDeleteModal
        open={confirmDelete}
        title={t`Delete this shot?`}
        description={t`Shot ${shot.id} and its notes will be removed from the machine. This cannot be undone.`}
        confirmLabel={t`Delete shot`}
        onClose={() => setConfirmDelete(false)}
        onConfirm={() => {
          setConfirmDelete(false);
          onDelete(shot.id);
        }}
      />
    </div>
  );
}

function NotesFields({ notes, update, flush }) {
  const { t } = useLingui();
  const ratio = toNumber(notes.ratio);
  return (
    <div className='max-w-text mt-4'>
      <Field label={t`Rating`}>
        <Choice
          ariaLabel={t`Rating`}
          value={notes.rating > 0 ? notes.rating : null}
          onChange={value => update('rating', value)}
          className='gap-5'
          items={[1, 2, 3, 4, 5].map(n => ({
            value: n,
            label: <span className='font-display text-[19px]'>{n}</span>,
            ariaLabel: t`${n} of 5`,
          }))}
        />
      </Field>
      <Field label={t`Taste`}>
        <Choice
          ariaLabel={t`Taste`}
          value={notes.balanceTaste}
          onChange={value => update('balanceTaste', value)}
          className='gap-5'
          items={[
            { value: 'bitter', label: t`Bitter` },
            { value: 'balanced', label: t`Balanced` },
            { value: 'sour', label: t`Sour` },
          ]}
        />
      </Field>
      <Field label={t`Beans`}>
        {id => (
          <Input
            id={id}
            width={240}
            value={notes.beanType}
            placeholder={t`Single origin or blend`}
            onInput={e => update('beanType', e.currentTarget.value)}
            onBlur={flush}
          />
        )}
      </Field>
      <Field label={t`Dose in`}>
        {id => (
          <Input
            id={id}
            width={120}
            unit='g'
            className={NUMBER_INPUT}
            type='number'
            step='0.1'
            inputMode='decimal'
            value={notes.doseIn}
            placeholder='18.0'
            onInput={e => update('doseIn', e.currentTarget.value)}
            onBlur={flush}
          />
        )}
      </Field>
      <Field
        label={t`Dose out`}
        help={ratio ? t`Ratio 1 : ${ratio.toFixed(2)}` : t`The ratio follows from both doses.`}
      >
        {id => (
          <Input
            id={id}
            width={120}
            unit='g'
            className={NUMBER_INPUT}
            type='number'
            step='0.1'
            inputMode='decimal'
            value={notes.doseOut}
            placeholder='36.0'
            onInput={e => update('doseOut', e.currentTarget.value)}
            onBlur={flush}
          />
        )}
      </Field>
      <Field label={t`Grind setting`}>
        {id => (
          <Input
            id={id}
            width={160}
            value={notes.grindSetting}
            placeholder={t`For example 2.5`}
            onInput={e => update('grindSetting', e.currentTarget.value)}
            onBlur={flush}
          />
        )}
      </Field>
    </div>
  );
}
