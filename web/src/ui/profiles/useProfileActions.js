// Profile actions shared by the list and the editor. The requests, their order and their error
// handling are the legacy ProfileList's, unchanged: select, favourite / unfavourite (optimistic,
// resync on failure), duplicate (save a copy, then reload quietly), delete, export with the SD card
// picture, import (JSON, Gaggiuino, Meticulous or Decent .tcl) and delete all.
import { useCallback, useContext, useRef, useState } from 'preact/hooks';
import { ApiServiceContext, machine } from '../../services/ApiService.js';
import { useProfileList } from '../../services/hooks.js';
import { downloadJson } from '../../utils/download.js';
import { exportProfileImage, importProfileImage } from '../../utils/profileImage.js';
import { isSystemProfile } from '../../utils/systemProfiles.js';
import { parseProfile } from '../../pages/ProfileList/utils.js';
import { stripMachineFields } from './profileModel.js';

// Profile images only exist with an SD card; without one the export carries no "image" field.
async function withExportedImage(profile) {
  const copy = { ...profile };
  delete copy.image;
  if (machine.value.capabilities.sdCard) {
    const image = await exportProfileImage(profile.id).catch(() => null);
    if (image) copy.image = image;
  }
  return copy;
}

export const MAX_FAVORITES = 10;

export function useProfileActions() {
  const apiService = useContext(ApiServiceContext);
  const list = useProfileList();
  const { profiles, invalidate, setLoading, setProfiles } = list;
  const [pendingById, setPendingById] = useState({});

  const favoriteCount = profiles.reduce((n, p) => n + (p.favorite ? 1 : 0), 0);
  const unfavoriteDisabled = favoriteCount <= 1;
  const favoriteDisabled = favoriteCount >= MAX_FAVORITES;

  const withPending = useCallback(async (id, kind, task) => {
    setPendingById(prev => ({ ...prev, [id]: kind }));
    try {
      return await task();
    } finally {
      setPendingById(prev => {
        const { [id]: _done, ...rest } = prev;
        return rest;
      });
    }
  }, []);

  const remove = useCallback(
    id =>
      withPending(id, 'delete', async () => {
        try {
          const response = await apiService.request({ tp: 'req:profiles:delete', id });
          if (response?.error) {
            await invalidate();
            return false;
          }
          setProfiles(prev => prev.filter(p => p.id !== id));
          return true;
        } catch {
          await invalidate();
          return false;
        }
      }),
    [apiService, setProfiles, invalidate, withPending],
  );

  // Exits early when the requested id is already pending, or already selected with nothing pending.
  const pendingSelection = useRef(null);
  const select = useCallback(
    async (id, alreadySelected) => {
      if (pendingSelection.current === id) return;
      if (alreadySelected && pendingSelection.current === null) return;
      pendingSelection.current = id;
      await withPending(id, 'select', async () => {
        try {
          await apiService.request({ tp: 'req:profiles:select', id });
        } catch {
          // Timeout or closed socket: the selection simply stays where it was.
        } finally {
          if (pendingSelection.current === id) pendingSelection.current = null;
        }
      });
    },
    [apiService, withPending],
  );

  const setFavorite = useCallback(
    (id, favorite) => {
      const apply = value =>
        setProfiles(prev => prev.map(p => (p.id === id ? { ...p, favorite: value } : p)));
      apply(favorite);
      return withPending(id, 'favorite', async () => {
        try {
          const response = await apiService.request({
            tp: favorite ? 'req:profiles:favorite' : 'req:profiles:unfavorite',
            id,
          });
          if (response?.error) {
            await invalidate();
            return;
          }
          apply(favorite);
        } catch {
          // Unknown outcome (the machine may have applied it): resync instead of guessing.
          await invalidate();
        }
      });
    },
    [apiService, setProfiles, invalidate, withPending],
  );

  const profilesRef = useRef(profiles);
  profilesRef.current = profiles;

  // The machine assigns the new id and may favourite the copy on its own, so the list is reloaded
  // quietly once the copy is saved. Resolves to the copy's id when the machine sent one.
  const duplicate = useCallback(
    (id, source) =>
      withPending(id, 'duplicate', async () => {
        const original = source ?? profilesRef.current.find(p => p.id === id);
        let newId = null;
        if (original) {
          const copy = stripMachineFields(original);
          copy.label = `${original.label} Copy`;
          try {
            const response = await apiService.request({ tp: 'req:profiles:save', profile: copy });
            newId = response?.profile?.id ?? null;
          } catch {
            // Resynced below.
          }
        }
        await invalidate();
        return newId;
      }),
    [apiService, invalidate, withPending],
  );

  const exportOne = useCallback(async profile => {
    const download = stripMachineFields(await withExportedImage(profile));
    downloadJson(download, `profile-${profile.id}.json`);
  }, []);

  const exportAll = useCallback(async () => {
    const exported = [];
    for (const p of profilesRef.current) {
      exported.push(stripMachineFields(await withExportedImage(p)));
    }
    downloadJson(exported, 'profiles.json');
  }, []);

  const importFile = useCallback(
    file =>
      new Promise(resolve => {
        const reader = new FileReader();
        reader.onload = async e => {
          const result = e.target.result;
          let count = 0;
          if (typeof result === 'string') {
            setLoading(true);
            try {
              const parsed = parseProfile(result);
              for (const { image, ...p } of parsed) {
                const response = await apiService.request({ tp: 'req:profiles:save', profile: p });
                const id = response?.profile?.id;
                if (id) count++;
                if (image && id && machine.value.capabilities.sdCard) {
                  await importProfileImage(id, image).catch(() => {});
                }
              }
            } catch {
              // Individual save errors surface as WS timeouts; the list reloads anyway.
            }
            await invalidate();
          }
          resolve(count);
        };
        reader.onerror = () => resolve(0);
        reader.readAsText(file);
      }),
    [apiService, setLoading, invalidate],
  );

  const clearAll = useCallback(async () => {
    setLoading(true);
    for (const p of profilesRef.current) {
      if (!p.selected && !isSystemProfile(p.id)) {
        await apiService.request({ tp: 'req:profiles:delete', id: p.id });
      }
    }
    await invalidate();
  }, [apiService, setLoading, invalidate]);

  return {
    ...list,
    pendingById,
    favoriteCount,
    favoriteDisabled,
    unfavoriteDisabled,
    remove,
    select,
    setFavorite,
    duplicate,
    exportOne,
    exportAll,
    importFile,
    clearAll,
  };
}
