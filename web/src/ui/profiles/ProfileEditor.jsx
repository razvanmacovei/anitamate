import { computed } from '@preact/signals';
import { useLocation } from 'preact-iso';
import { useContext, useEffect, useMemo, useRef, useState } from 'preact/hooks';
import { Trans, useLingui } from '@lingui/react/macro';
import { ApiServiceContext, machine } from '../../services/ApiService.js';
import { isSystemProfile } from '../../utils/systemProfiles.js';
import { buildStatisticsProfileHref } from '../../pages/Statistics/utils/statisticsRoute.js';
import { Pill, TextLink } from '../Controls.jsx';
import { Field, Toggle } from '../Field.jsx';
import { ListRow } from '../ListRow.jsx';
import { PageTitle } from '../PageTitle.jsx';
import { ErrorState, Loading } from '../States.jsx';
import { Tabs } from '../Tabs.jsx';
import { useIsDesktop } from '../useMediaQuery.js';
import { ConfirmDialog } from './ConfirmDialog.jsx';
import { InlineFigure } from './FigureEdit.jsx';
import { PhaseFields } from './PhaseFields.jsx';
import { ProfileCurve } from './ProfileCurve.jsx';
import { PictureDisc, PictureLinks, useProfilePicture } from './ProfilePicture.jsx';
import { useProfileActions } from './useProfileActions.js';
import {
  decimalsFor,
  finalWeightTarget,
  newPhase,
  newProfileTemplate,
  num,
  stripMachineFields,
  totalDuration,
} from './profileModel.js';
import {
  getProfilePhases,
  removePhaseAt,
  updatePhaseAt,
} from '../../pages/ProfileEdit/profilePhases.js';

const connected = computed(() => machine.value.connected);
const pressureAvailable = computed(() => machine.value.capabilities.pressure);

// What counts as an edit: everything but the machine's bookkeeping.
const fingerprint = data => {
  if (!data) return '';
  const { selected: _s, favorite: _f, ...rest } = data;
  return JSON.stringify(rest);
};

function withPhases(profile) {
  return { ...profile, phases: Array.isArray(profile?.phases) ? profile.phases : [] };
}

/** New profiles start with a choice of kind, as before (legacy ProfileTypeSelection). */
function TypeChoice({ onSelect }) {
  const { t } = useLingui();
  return (
    <div className='max-w-form'>
      <PageTitle title={t`New profile`} size='lg' />
      <p className='text-body text-roast mt-3'>
        <Trans>Which kind of profile?</Trans>
      </p>
      <ul className='mt-6' role='list'>
        <li>
          <ListRow onClick={() => onSelect('standard')} aria-label={t`Select simple profile type`}>
            <span className='font-display text-ink block text-[22px] leading-[1.2]'>
              <Trans context='profile type'>Simple</Trans>
            </span>
            <span className='text-body text-roast mt-1 block font-medium'>
              <Trans>Phases that run the pump at a power, for a time or up to a weight.</Trans>
            </span>
          </ListRow>
        </li>
        <li>
          <ListRow onClick={() => onSelect('pro')} aria-label={t`Select Pro profile type`}>
            <span className='font-display text-ink block text-[22px] leading-[1.2]'>
              <Trans context='profile type'>Pro</Trans>
            </span>
            <span className='text-body text-roast mt-1 block font-medium'>
              <Trans>Pressure and flow targets, ramps and stop conditions for every phase.</Trans>
            </span>
          </ListRow>
        </li>
      </ul>
    </div>
  );
}

/**
 * The profile editor (spec 5.4): inline-editable name and description, the recipe sentence with
 * editable figures, the curve with draggable points, phase words, the selected phase's fields,
 * and a footer band with Save / Save as new while there are unsaved changes.
 *
 * @param {object} props
 * @param {string} props.id profile id or 'new'
 * @param {boolean} [props.embedded] shown next to the list (desktop): stays here after saving
 * @param {(dirty: boolean) => void} [props.onDirtyChange]
 */
export function ProfileEditor({ id, embedded = false, onDirtyChange }) {
  const { t } = useLingui();
  const apiService = useContext(ApiServiceContext);
  const location = useLocation();
  const desktop = useIsDesktop();
  const actions = useProfileActions();
  const isNew = id === 'new';
  const [data, setData] = useState(() => (isNew ? newProfileTemplate() : null));
  const [original, setOriginal] = useState(() => (isNew ? null : ''));
  const [loadError, setLoadError] = useState(false);
  const [saving, setSaving] = useState(false);
  const [saveError, setSaveError] = useState(false);
  const [saved, setSaved] = useState(false);
  const [current, setCurrent] = useState(0);
  const [confirmDelete, setConfirmDelete] = useState(false);
  const [attempt, setAttempt] = useState(0);
  const picture = useProfilePicture(isNew ? null : id);

  useEffect(() => {
    window.scrollTo(0, 0);
  }, [id]);

  // Load once per id while connected; a reconnect never throws away edits.
  const loadedFor = useRef(null);
  const isConnected = connected.value;
  useEffect(() => {
    if (isNew || !isConnected || loadedFor.current === `${id}:${attempt}`) return;
    loadedFor.current = `${id}:${attempt}`;
    let cancelled = false;
    setLoadError(false);
    apiService
      .request({ tp: 'req:profiles:load', id })
      .then(response => {
        if (cancelled) return;
        if (!response?.profile) {
          setLoadError(true);
          return;
        }
        const profile = withPhases(response.profile);
        setData(profile);
        setOriginal(fingerprint(profile));
      })
      .catch(() => {
        if (!cancelled) setLoadError(true);
      });
    return () => {
      cancelled = true;
      if (loadedFor.current === `${id}:${attempt}`) loadedFor.current = null;
    };
  }, [id, isNew, isConnected, apiService, attempt]);

  const dirty = !!data && (isNew || fingerprint(data) !== original);
  // A new profile only has something to lose once its kind is chosen.
  const unsaved = isNew ? !!data?.type : dirty;
  useEffect(() => {
    onDirtyChange?.(unsaved);
  }, [unsaved, onDirtyChange]);
  useEffect(() => () => onDirtyChange?.(false), [onDirtyChange]);
  useEffect(() => {
    if (dirty) setSaved(false);
  }, [dirty]);
  // "Saved" is a confirmation, not a state: it folds away after a moment.
  useEffect(() => {
    if (!saved) return undefined;
    const timer = setTimeout(() => setSaved(false), 2500);
    return () => clearTimeout(timer);
  }, [saved]);

  const listEntry = actions.profiles.find(p => p.id === id);
  const phases = getProfilePhases(data);
  const pro = data?.type === 'pro';
  const index = Math.min(current, Math.max(0, phases.length - 1));
  const timelineTotal = useMemo(() => totalDuration(phases), [phases]);

  const update = patch => setData(prev => ({ ...prev, ...patch }));
  const setPhase = (i, phase) =>
    setData(prev => ({ ...prev, phases: updatePhaseAt(getProfilePhases(prev), i, phase) }));

  if (!isNew && loadError) {
    return (
      <ErrorState
        title={t`The profile could not be loaded`}
        action={
          <TextLink onClick={() => setAttempt(a => a + 1)}>
            <Trans>Try again</Trans>
          </TextLink>
        }
      >
        <Trans>Check that the machine is on and connected, then try again.</Trans>
      </ErrorState>
    );
  }
  if (!data) return <Loading />;
  if (!data.type) return <TypeChoice onSelect={type => update({ type })} />;

  const label = data.label ?? '';
  const isSystem = isSystemProfile(data.id);
  const selected = listEntry?.selected ?? data.selected;
  const favorite = listEntry?.favorite ?? data.favorite;
  const favoriteToggleDisabled = favorite ? actions.unfavoriteDisabled : actions.favoriteDisabled;
  const pending = actions.pendingById[id];
  const weight = finalWeightTarget(phases);

  const save = async asNew => {
    setSaving(true);
    setSaveError(false);
    let payload = data;
    if (asNew) {
      payload = stripMachineFields(data);
      const savedLabel = listEntry?.label;
      if (payload.label === savedLabel) payload.label = `${payload.label} Copy`;
    } else if (listEntry) {
      // Keep favourite and selection as the machine has them now (they can change meanwhile).
      payload = { ...data, favorite: listEntry.favorite, selected: listEntry.selected };
    }
    let response;
    try {
      response = await apiService.request({ tp: 'req:profiles:save', profile: payload });
    } catch {
      response = { error: true };
    }
    if (response?.error || !response?.profile) {
      // Rejected by the machine: keep the form as the user left it and stay on the page.
      setSaving(false);
      setSaveError(true);
      return;
    }
    await actions.invalidate();
    setSaving(false);
    if (!embedded) {
      location.route('/profiles');
      return;
    }
    if (asNew || isNew) {
      onDirtyChange?.(false);
      location.route(`/profiles/${response.profile.id}`);
      return;
    }
    const profile = withPhases(response.profile);
    setData(profile);
    setOriginal(fingerprint(profile));
    setSaved(true);
  };

  const onDuplicate = async () => {
    const newId = await actions.duplicate(id);
    if (newId) location.route(`/profiles/${newId}`);
  };

  const onDelete = async () => {
    setConfirmDelete(false);
    const ok = await actions.remove(id);
    if (ok) {
      onDirtyChange?.(false);
      location.route('/profiles');
    }
  };

  const addPhase = () => {
    setData(prev => ({ ...prev, phases: [...getProfilePhases(prev), newPhase(prev.type)] }));
    setCurrent(phases.length);
  };
  const removePhase = i => {
    setData(prev => ({ ...prev, phases: removePhaseAt(getProfilePhases(prev), i) }));
    setCurrent(Math.max(0, i - 1));
  };

  // Recipe sentence figures.
  const temperature = num(data.temperature, 0);
  const tempFigure = (
    <InlineFigure
      value={temperature}
      unit='°C'
      step={0.5}
      min={0}
      max={150}
      decimals={decimalsFor(temperature)}
      label={t`Temperature`}
      onChange={v => update({ temperature: v })}
    />
  );
  const dose = num(data.dose, 0);
  const doseFigure =
    dose > 0 ? (
      <InlineFigure
        value={dose}
        unit='g'
        step={0.1}
        min={0}
        max={100}
        decimals={1}
        label={t`Dose`}
        onChange={v => update({ dose: v })}
      />
    ) : null;
  const outFigure = weight ? (
    <InlineFigure
      value={weight.value}
      unit='g'
      step={0.5}
      min={0}
      max={500}
      decimals={1}
      label={t`Target weight`}
      onChange={v =>
        setPhase(weight.phaseIndex, {
          ...phases[weight.phaseIndex],
          targets: phases[weight.phaseIndex].targets.map(tg =>
            tg === weight.target ? { ...tg, value: v } : tg,
          ),
        })
      }
    />
  ) : null;
  const timeFigure = (
    <InlineFigure
      value={timelineTotal}
      unit='s'
      step={1}
      min={Math.max(0, timelineTotal - num(phases[phases.length - 1]?.duration, 0))}
      max={3600}
      decimals={decimalsFor(timelineTotal)}
      label={t`Total time`}
      onChange={v => {
        // The total is changed through the last phase.
        const last = phases.length - 1;
        if (last < 0) return;
        const d = Math.max(0, num(phases[last].duration, 0) + (v - timelineTotal));
        setPhase(last, { ...phases[last], duration: Math.round(d * 10) / 10 });
      }}
    />
  );

  const statusText = saving
    ? t`Saving`
    : saveError
      ? null
      : dirty
        ? isNew
          ? t`Not saved yet`
          : t`Unsaved changes`
        : saved
          ? t`Saved`
          : null;
  const showFooter = dirty || saved || saveError;
  const canSave = !saving && phases.length > 0 && label.trim() !== '';

  return (
    <div className='pf-editor @container'>
      <header className='desk:gap-6 flex items-start gap-4'>
        <PictureDisc picture={picture} />
        <div className='min-w-0 flex-1'>
          <div className='flex flex-wrap items-baseline justify-between gap-x-8 gap-y-2'>
            <h1 className='m-0 min-w-0 flex-[1_1_260px]'>
              <input
                className='pf-name text-h1-sm desk:text-h1-lg'
                value={label}
                aria-label={t`Profile name`}
                placeholder={t`Name this profile`}
                required
                onInput={e => update({ label: e.currentTarget.value })}
              />
            </h1>
            {!isNew && (
              <div className='flex items-baseline gap-[22px]'>
                <TextLink onClick={onDuplicate} disabled={!!pending}>
                  <Trans>Duplicate</Trans>
                </TextLink>
                <TextLink onClick={() => actions.exportOne(data)}>
                  <Trans>Export</Trans>
                </TextLink>
                {!isSystem && (
                  <TextLink
                    tone='rust'
                    disabled={!!selected || !!pending}
                    title={selected ? t`The selected profile can't be deleted` : undefined}
                    onClick={() => setConfirmDelete(true)}
                  >
                    <Trans>Delete</Trans>
                  </TextLink>
                )}
              </div>
            )}
          </div>
          <textarea
            className='pf-desc'
            rows={1}
            value={data.description ?? ''}
            aria-label={t`Description`}
            placeholder={t`Add a description`}
            onInput={e => update({ description: e.currentTarget.value })}
          />
        </div>
      </header>

      {(!isNew || (data.type === 'standard' && pressureAvailable.value)) && (
        <div className='mt-3 flex flex-wrap items-baseline gap-x-[22px] gap-y-2'>
          {!isNew &&
            (selected ? (
              <span className='text-caption text-roast'>
                <Trans>In use</Trans>
              </span>
            ) : (
              <TextLink disabled={!!pending} onClick={() => actions.select(id, selected)}>
                <Trans>Use this profile</Trans>
              </TextLink>
            ))}
          {!isNew && (
            <TextLink
              disabled={favoriteToggleDisabled || !!pending}
              aria-pressed={!!favorite}
              title={
                favoriteToggleDisabled
                  ? favorite
                    ? t`At least one favourite stays`
                    : t`Ten favourites at most`
                  : undefined
              }
              onClick={() => actions.setFavorite(id, !favorite)}
            >
              {favorite ? t`Unfavourite` : t`Favourite`}
            </TextLink>
          )}
          {!isNew && (
            <TextLink
              href={buildStatisticsProfileHref({
                source: 'gaggimate',
                profileName: listEntry?.label ?? label,
              })}
            >
              <Trans>Statistics</Trans>
            </TextLink>
          )}
          {data.type === 'standard' && pressureAvailable.value && (
            <TextLink onClick={() => update({ type: 'pro' })} title={t`Convert to Pro`}>
              <Trans>Convert to Pro</Trans>
            </TextLink>
          )}
        </div>
      )}
      {picture.enabled && (
        <div className='mt-3'>
          <PictureLinks picture={picture} profileId={isNew ? null : id} />
        </div>
      )}

      <p className='pf-recipe'>
        {doseFigure && outFigure ? (
          <Trans>
            Brew at {tempFigure}, {doseFigure} in, {outFigure} out, in about {timeFigure}.
          </Trans>
        ) : doseFigure ? (
          <Trans>
            Brew at {tempFigure}, {doseFigure} in, in about {timeFigure}.
          </Trans>
        ) : outFigure ? (
          <Trans>
            Brew at {tempFigure}, {outFigure} out, in about {timeFigure}.
          </Trans>
        ) : (
          <Trans>
            Brew at {tempFigure}, in about {timeFigure}.
          </Trans>
        )}
        {!doseFigure && (
          <>
            {' '}
            <TextLink onClick={() => update({ dose: 18 })} className='align-baseline'>
              <Trans>Add the dose</Trans>
            </TextLink>
          </>
        )}
      </p>

      {phases.length > 0 && (
        <div className='mt-8'>
          <ProfileCurve
            phases={phases}
            pro={pro}
            selected={index}
            onSelect={setCurrent}
            onChangePhase={setPhase}
            height={desktop ? 220 : 180}
          />
        </div>
      )}

      <div className='mt-4 flex flex-wrap items-baseline gap-x-[30px]'>
        {phases.length > 0 && (
          <Tabs
            ariaLabel={t`Phases`}
            items={phases.map((p, i) => ({ value: i, label: p.name || t`Phase ${i + 1}` }))}
            value={index}
            onChange={setCurrent}
            className='flex-wrap gap-x-[30px] gap-y-1'
          />
        )}
        <TextLink onClick={addPhase} aria-label={t`Add new brew phase`}>
          <Trans>Add phase</Trans>
        </TextLink>
      </div>

      {phases.length === 0 ? (
        <p className='text-body text-roast mt-6'>
          <Trans>No phases yet. Add a phase to configure brewing.</Trans>
        </p>
      ) : (
        <div className='mt-4'>
          <PhaseFields
            key={index}
            phase={phases[index]}
            index={index}
            phases={phases}
            pro={pro}
            pressureAvailable={!!pressureAvailable.value}
            onChange={phase => setPhase(index, phase)}
            onRemove={() => removePhase(index)}
          />
        </div>
      )}

      <section className='pf-phase mt-10'>
        <h2 className='text-h3 m-0'>
          <Trans>Profile</Trans>
        </h2>
        <Field
          label={t`Care profile`}
          help={t`For cleaning and maintenance. Listed under Care, apart from brew profiles.`}
        >
          {fid => (
            <Toggle
              id={fid}
              checked={!!data.utility || isSystem}
              disabled={isSystem}
              onChange={on => update({ utility: !!on })}
            />
          )}
        </Field>
      </section>

      <div className='pf-footer' data-show={showFooter ? 'true' : 'false'} inert={!showFooter}>
        {(dirty || saveError) && (
          <Pill onClick={() => save(false)} disabled={!canSave}>
            <Trans>Save</Trans>
          </Pill>
        )}
        {!isNew && dirty && (
          <TextLink onClick={() => save(true)} disabled={!canSave}>
            <Trans>Save as new</Trans>
          </TextLink>
        )}
        {saveError ? (
          <span className='text-caption text-rust' role='alert'>
            <Trans>The machine did not save the profile</Trans>
          </span>
        ) : (
          statusText && (
            <span className='text-caption text-roast' role='status'>
              {statusText}
            </span>
          )
        )}
      </div>

      <ConfirmDialog
        open={confirmDelete}
        onClose={() => setConfirmDelete(false)}
        title={t`Delete ${label}?`}
        confirmLabel={t`Delete`}
        onConfirm={onDelete}
      >
        <Trans>The profile is removed from the machine.</Trans>
      </ConfirmDialog>
    </div>
  );
}
