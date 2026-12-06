import { Fragment } from 'preact';
import { useCallback, useEffect, useMemo, useRef, useState } from 'preact/hooks';
import { Trans, useLingui } from '@lingui/react/macro';
import { requestSettings, requestJson } from '../../utils/settingsRequest.js';
import { downloadJson } from '../../utils/download.js';
import { machine } from '../../services/ApiService.js';
import {
  MACHINE_PROFILES,
  MAX_PROFILE_BYTES,
  normalizeProfile,
  parseProfileSelection,
  profileProblems,
  profileToForm,
  currentProfileValues,
  changedProfileValues,
  profileSupported,
  PROFILE_FIELDS,
} from '../../utils/machineProfiles.js';
import { Field, Select } from '../Field.jsx';
import { TextLink } from '../Controls.jsx';
import { InlineNotice } from '../States.jsx';
import { Links, Note } from './parts.jsx';

/**
 * Machine configuration picker, shared by Settings > Machine and the setup wizard. Same catalog,
 * import, export, delete and apply behaviour as before the redesign; only the markup changed
 * (a settings row with a select, then text links and inline notices).
 */
export function MachineProfileControl({
  formData,
  setFields,
  wizard = false,
  disabled = false,
  onProfileResolved,
}) {
  const { t } = useLingui();
  const fileInput = useRef();
  const [activeId, setActiveId] = useState(null);
  const refreshActive = () =>
    requestSettings()
      .then(saved => {
        setActiveId(parseProfileSelection(saved.machineProfileSelection)?.id || '');
      })
      .catch(() => setActiveId(null));
  useEffect(() => {
    refreshActive();
  }, [formData.machineProfileSelection]);
  const [error, setError] = useState('');
  const [imported, setImported] = useState([]);
  const [definitionHashes, setDefinitionHashes] = useState({});
  const updateCatalog = useCallback(profiles => {
    if (!Array.isArray(profiles)) throw new Error('Invalid machine profile library response.');
    setDefinitionHashes(Object.fromEntries(profiles.map(profile => [profile.id, profile.hash])));
    setImported(
      profiles.filter(profile => !MACHINE_PROFILES.some(builtin => builtin.id === profile.id)),
    );
  }, []);
  const [busy, setBusy] = useState(false);
  const [loadingLibrary, setLoadingLibrary] = useState(true);
  const [libraryError, setLibraryError] = useState('');
  const [libraryReload, setLibraryReload] = useState(0);
  useEffect(() => {
    let cancelled = false;
    setLoadingLibrary(true);
    setLibraryError('');
    requestJson('/api/machine-profiles')
      .then(profiles => {
        if (!cancelled) updateCatalog(profiles);
      })
      .catch(err => {
        if (!cancelled) setLibraryError(err.message);
      })
      .finally(() => {
        if (!cancelled) setLoadingLibrary(false);
      });
    return () => {
      cancelled = true;
    };
  }, [updateCatalog, libraryReload]);
  const selection = useMemo(
    () => parseProfileSelection(formData.machineProfileSelection),
    [formData.machineProfileSelection],
  );
  const [resolvedImport, setResolvedImport] = useState(null);
  const [loadingProfile, setLoadingProfile] = useState(false);
  const [profileMissing, setProfileMissing] = useState(false);
  useEffect(() => {
    let cancelled = false;
    const selected = parseProfileSelection(formData.machineProfileSelection);
    setProfileMissing(false);
    if (!selected || selected.settings || MACHINE_PROFILES.some(p => p.id === selected.id)) {
      setLoadingProfile(false);
      return;
    }
    setLoadingProfile(true);
    requestJson(`/api/machine-profiles?id=${encodeURIComponent(selected.id)}`)
      .then(profile => {
        if (!cancelled) setResolvedImport(normalizeProfile(profile));
      })
      .catch(() => {
        if (!cancelled) setProfileMissing(true);
      })
      .finally(() => {
        if (!cancelled) setLoadingProfile(false);
      });
    return () => {
      cancelled = true;
    };
  }, [formData.machineProfileSelection, imported]);
  const selected = selection?.settings
    ? selection
    : MACHINE_PROFILES.find(p => p.id === selection?.id) ||
      (resolvedImport?.id === selection?.id ? resolvedImport : null);
  useEffect(() => {
    onProfileResolved?.(selected);
  }, [selected, onProfileResolved]);
  const selectedName = selected?.name || selection?.id;
  const profiles = [...MACHINE_PROFILES, ...imported];
  if (selection && !profiles.some(p => p.id === selection.id))
    profiles.push(selected || { id: selection.id, name: selection.id });
  const controllerKnown = !!(formData.machineProfileBoard || machine.value.hardware);
  const compatibleProfiles = [];
  const incompatibleProfiles = [];
  profiles.sort((a, b) => a.name.localeCompare(b.name));
  for (const profile of profiles) {
    const incompatible =
      controllerKnown && profileProblems(profile, formData, machine.value).length > 0;
    (incompatible ? incompatibleProfiles : compatibleProfiles).push(profile);
  }
  const updated = !!(
    selection?.hash &&
    definitionHashes[selection.id] &&
    selection.hash !== definitionHashes[selection.id]
  );
  const problems = selected ? profileProblems(selected, formData, machine.value) : [];
  const currentValues = currentProfileValues(
    formData,
    formData.machineProfileCapabilities || machine.value.capabilities,
    !!formData.machineHardwareConfiguration,
  );
  const changedKeys = new Set(
    selected ? changedProfileValues(selected, currentValues).map(([key]) => key) : [],
  );
  const modified = selected && problems.length === 0 && !updated && changedKeys.size > 0;
  const formatValue = (key, value) => {
    if (typeof value === 'boolean') return value ? t`Enabled` : t`Disabled`;
    if (PROFILE_FIELDS[key]?.options?.[value]) return PROFILE_FIELDS[key].options[value];
    if (key.endsWith('Resistance')) return `${value / 1000} kΩ`;
    if (PROFILE_FIELDS[key]?.label.includes('(°C)')) return `${value} °C`;
    return String(value);
  };

  const selectProfile = async id => {
    setBusy(true);
    try {
      setError('');
      let profile = profiles.find(p => p.id === id);
      if (profile && !profile.settings)
        profile = normalizeProfile(
          await requestJson(`/api/machine-profiles?id=${encodeURIComponent(id)}`),
        );
      const unsupported = Object.fromEntries(
        Object.keys(PROFILE_FIELDS)
          .filter(
            key =>
              !profileSupported(
                key,
                formData.machineProfileCapabilities || {},
                !!formData.machineHardwareConfiguration,
              ),
          )
          .map(key => [key, undefined]),
      );
      setFields({
        ...unsupported,
        ...(profile ? profileToForm(profile) : { machineProfileSelection: '' }),
      });
    } catch (err) {
      setError(err.message);
    } finally {
      setBusy(false);
    }
  };
  const importProfile = async event => {
    const file = event.currentTarget.files?.[0];
    event.currentTarget.value = '';
    if (!file) return;
    setBusy(true);
    try {
      if (file.size > MAX_PROFILE_BYTES) throw new Error(t`Profile is too large.`);
      const profile = normalizeProfile(JSON.parse(await file.text()));
      if (MACHINE_PROFILES.some(p => p.id === profile.id))
        throw new Error(t`Use a different ID for a customized built-in profile.`);
      if (
        imported.some(p => p.id === profile.id) &&
        !window.confirm(t`Replace this imported profile?`)
      )
        return;
      const body = new URLSearchParams({
        profile: JSON.stringify(profile),
        replace: imported.some(p => p.id === profile.id) ? '1' : '0',
      });
      await requestJson('/api/machine-profiles', { method: 'POST', body });
      updateCatalog(await requestJson('/api/machine-profiles'));
      // Replacing the applied file must not silently prefill its new values.
      if (selection?.id !== profile.id) setFields(profileToForm(profile));
      setError('');
    } catch (err) {
      setError(err.message);
    } finally {
      setBusy(false);
    }
  };
  const exportSavedProfile = async () => {
    try {
      const saved = await requestSettings();
      if (saved.machineHardwareReady === false)
        throw new Error(
          t`Wait for the controller to confirm the applied configuration before exporting.`,
        );
      const name = window.prompt(
        t`Name for the exported configuration`,
        selectedName || t`Custom machine`,
      );
      if (!name) return;
      const id = `custom-${Date.now()}`;
      const savedProfile = parseProfileSelection(saved.machineProfileSelection);
      const profile = normalizeProfile({
        schemaVersion: 1,
        id,
        name,
        revision: 1,
        ...(savedProfile?.locks ? { locks: savedProfile.locks } : {}),
        requires: {
          dualBoiler: !!saved.machineProfileCapabilities?.dualBoiler,
          pressure: !!saved.machineProfileCapabilities?.pressure,
        },
        settings: currentProfileValues(
          saved,
          saved.machineProfileCapabilities,
          !!saved.machineHardwareConfiguration,
        ),
      });
      downloadJson(profile, `${id}.json`);
      setError('');
    } catch (err) {
      setError(err.message);
    }
  };
  const canDelete =
    selection &&
    activeId !== null &&
    selection.id !== activeId &&
    imported.some(p => p.id === selection.id) &&
    !MACHINE_PROFILES.some(p => p.id === selection.id);
  const deleteImportedProfile = async () => {
    if (!canDelete || !window.confirm(t`Delete this imported profile?`)) return;
    setBusy(true);
    try {
      await requestJson(`/api/machine-profiles?id=${encodeURIComponent(selection.id)}`, {
        method: 'DELETE',
      });
      setImported(current => current.filter(p => p.id !== selection.id));
      setFields({ machineProfileSelection: '' });
      setError('');
    } catch (err) {
      setError(err.message);
    } finally {
      setBusy(false);
    }
  };

  const locked = disabled || busy || loadingLibrary;
  const picker = id => (
    <Select
      id={id}
      width={wizard ? '100%' : 280}
      value={selection?.id || ''}
      disabled={locked}
      onFocus={refreshActive}
      aria-label={wizard ? t`Configuration preset` : undefined}
      onChange={event => selectProfile(event.currentTarget.value)}
    >
      {wizard ? (
        <option value='' disabled>{t`Select a configuration preset`}</option>
      ) : (
        <option value=''>{t`Custom`}</option>
      )}
      {compatibleProfiles.map(profile => (
        <option key={profile.id} value={profile.id}>
          {profile.name}
        </option>
      ))}
      {incompatibleProfiles.length > 0 && (
        <optgroup label={t`Not compatible with this machine`}>
          {incompatibleProfiles.map(profile => (
            <option key={profile.id} value={profile.id}>
              {profile.name}
            </option>
          ))}
        </optgroup>
      )}
    </Select>
  );

  return (
    <div>
      {wizard ? (
        <div className='py-[14px]'>{picker()}</div>
      ) : (
        <Field
          label={t`Configuration`}
          help={t`Selecting one prefills the values. Save to apply. Choose Custom to edit machine values.`}
        >
          {id => picker(id)}
        </Field>
      )}
      <Links className='pb-2'>
        <TextLink disabled={locked} onClick={() => fileInput.current.click()}>
          {t`Import a configuration`}
        </TextLink>
        {!wizard && (
          <>
            <TextLink disabled={locked} onClick={exportSavedProfile}>
              {t`Export the saved configuration`}
            </TextLink>
            {canDelete && (
              <TextLink tone='danger' disabled={locked} onClick={deleteImportedProfile}>
                {t`Delete this imported configuration`}
              </TextLink>
            )}
          </>
        )}
      </Links>
      <div className='flex flex-col items-center gap-3 pt-2'>
        {updated && (
          <div
            role='status'
            className='flex flex-wrap items-baseline justify-center gap-x-7 gap-y-2 text-center'
          >
            <InlineNotice tone='warning'>
              <Trans>This configuration has a newer version.</Trans>
            </InlineNotice>
            <TextLink
              disabled={disabled || busy || loadingProfile}
              onClick={() => selectProfile(selection.id)}
            >
              {t`Load it`}
            </TextLink>
          </div>
        )}
        {selection && !selected && !loadingProfile && profileMissing && (
          <InlineNotice tone='warning'>
            <Trans>
              The applied profile is unavailable. Your saved machine settings are unchanged.
            </Trans>
          </InlineNotice>
        )}
        {!wizard && selected && modified && (
          <div
            role='status'
            className='flex flex-wrap items-baseline justify-center gap-x-7 gap-y-2 text-center'
          >
            <Note>
              <Trans>Settings differ from this configuration.</Trans>
            </Note>
            <TextLink
              disabled={disabled || busy || loadingProfile}
              onClick={() => selectProfile(selection.id)}
            >
              {t`Restore its defaults`}
            </TextLink>
          </div>
        )}
        {!wizard && selected && (
          <details className='group'>
            <summary className='am-link cursor-pointer list-none [&::-webkit-details-marker]:hidden'>
              <span className='group-open:hidden'>{t`Show its values`}</span>
              <span className='hidden group-open:inline'>{t`Hide its values`}</span>
            </summary>
            <dl className='m-0 mt-4 grid grid-cols-[minmax(0,max-content)_minmax(0,1fr)] gap-x-6 gap-y-2'>
              {Object.entries(selected.settings).map(([key, value]) => {
                const changed = changedKeys.has(key) && currentValues[key] !== undefined;
                return (
                  <Fragment key={key}>
                    <dt className='text-small text-latte'>
                      {(PROFILE_FIELDS[key]?.label || key).replace('(Ω)', '(kΩ)')}
                    </dt>
                    <dd className={`text-small m-0 ${changed ? 'text-honey' : 'text-cream'}`}>
                      {formatValue(key, value)}
                      {changed && (
                        <span className='text-latte'>
                          {', '}
                          {t`now ${formatValue(key, currentValues[key])}`}
                        </span>
                      )}
                    </dd>
                  </Fragment>
                );
              })}
            </dl>
          </details>
        )}
        {problems.map(problem => (
          <InlineNotice key={problem} tone='warning'>
            {problem}
          </InlineNotice>
        ))}
        {error && <InlineNotice tone='error'>{error}</InlineNotice>}
        {libraryError && (
          <div className='flex flex-wrap items-baseline justify-center gap-x-7 gap-y-2 text-center'>
            <InlineNotice tone='error'>{libraryError}</InlineNotice>
            <TextLink disabled={locked} onClick={() => setLibraryReload(value => value + 1)}>
              {t`Try again`}
            </TextLink>
          </div>
        )}
      </div>
      <input
        ref={fileInput}
        type='file'
        accept='.json,application/json'
        className='hidden'
        onChange={importProfile}
      />
    </div>
  );
}
