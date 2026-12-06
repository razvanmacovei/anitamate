import { computed } from '@preact/signals';
import { useCallback, useContext, useEffect, useRef, useState } from 'preact/hooks';
import { Trans, useLingui } from '@lingui/react/macro';
import { ApiServiceContext, machine } from '../../services/ApiService.js';
import { drawProfileCover } from '../../utils/profileCover.js';
import {
  ACCEPTED_IMAGE_TYPES,
  canvasToDeviceImage,
  deleteProfileImage,
  deviceImageToCanvas,
  drawToCanvas,
  fetchProfileImage,
  isGif,
  uploadProfileImage,
} from '../../utils/profileImage.js';
import { InlineNotice } from '../States.jsx';

const sdCard = computed(() => !!machine.value.capabilities.sdCard);

/**
 * Profile pictures live on the SD card (legacy ProfileImageUpload): upload a file, draw one from
 * the saved profile, or remove it. Without an SD card there is nothing to show (the art then
 * shows the profile's curve).
 */
export function useProfilePicture(profileId) {
  const { t } = useLingui();
  const apiService = useContext(ApiServiceContext);
  const [preview, setPreview] = useState(null);
  const [busy, setBusy] = useState(false);
  const [error, setError] = useState('');
  const input = useRef(null);
  const enabled = sdCard.value;

  useEffect(() => {
    setPreview(null);
    setError('');
    if (!enabled || !profileId) return undefined;
    let cancelled = false;
    fetchProfileImage(profileId)
      .then(buffer => {
        if (!cancelled) setPreview(buffer ? deviceImageToCanvas(buffer).toDataURL() : null);
      })
      .catch(() => {});
    return () => {
      cancelled = true;
    };
  }, [profileId, enabled]);

  const onFile = useCallback(
    async e => {
      const file = e.target.files?.[0];
      e.target.value = '';
      if (!file) return;
      setError('');
      if (await isGif(file, file.name)) {
        setError(t`GIF images are not supported. Please use PNG, JPEG, WebP or BMP.`);
        return;
      }
      if (!ACCEPTED_IMAGE_TYPES.includes(file.type)) {
        setError(t`Unsupported file type. Please use PNG, JPEG, WebP or BMP.`);
        return;
      }
      setBusy(true);
      try {
        const canvas = await drawToCanvas(file);
        await uploadProfileImage(profileId, canvasToDeviceImage(canvas));
        setPreview(canvas.toDataURL());
      } catch (err) {
        setError(err.message || t`Could not read this image.`);
      } finally {
        setBusy(false);
      }
    },
    [profileId, t],
  );

  // Draws from the profile as the machine stores it, so equal profiles get equal pictures.
  const generate = useCallback(async () => {
    setBusy(true);
    setError('');
    try {
      const response = await apiService.request({ tp: 'req:profiles:load', id: profileId });
      if (!response?.profile) throw new Error(t`Could not load the saved profile.`);
      const canvas = await drawProfileCover(response.profile);
      await uploadProfileImage(profileId, canvasToDeviceImage(canvas));
      setPreview(canvas.toDataURL());
    } catch (err) {
      setError(err.message || t`Could not generate an image.`);
    } finally {
      setBusy(false);
    }
  }, [apiService, profileId, t]);

  const remove = useCallback(async () => {
    setBusy(true);
    setError('');
    try {
      await deleteProfileImage(profileId);
      setPreview(null);
    } catch (err) {
      setError(err.message);
    } finally {
      setBusy(false);
    }
  }, [profileId]);

  return {
    enabled,
    preview,
    busy,
    error,
    input,
    onFile,
    pick: () => input.current?.click(),
    generate,
    remove,
  };
}

/** The hidden file input the picture menu's "Add a picture" opens. */
export function PictureInput({ picture }) {
  const { t } = useLingui();
  if (!picture.enabled) return null;
  return (
    <input
      ref={picture.input}
      type='file'
      accept={ACCEPTED_IMAGE_TYPES.join(',')}
      className='hidden'
      aria-label={t`Profile image`}
      onChange={picture.onFile}
    />
  );
}

/**
 * The picture's actions, for the menu behind the profile art (plan 7.2: tap the art to change the
 * picture): add or replace, draw one from the profile, remove. A new profile has no id yet, so it
 * only says why there is nothing to do.
 */
export function usePictureMenu(picture, profileId) {
  const { t } = useLingui();
  if (!picture.enabled) return [];
  if (!profileId) {
    return [{ key: 'first', note: true, label: t`Save the profile first to add a picture.` }];
  }
  const items = [
    {
      key: 'pick',
      label: picture.preview ? t`Replace the picture` : t`Add a picture`,
      disabled: picture.busy,
      onClick: picture.pick,
    },
    {
      key: 'draw',
      label: t`Draw one from the profile`,
      disabled: picture.busy,
      onClick: picture.generate,
    },
  ];
  if (picture.preview) {
    items.push({
      key: 'remove',
      label: t`Remove the picture`,
      tone: 'danger',
      disabled: picture.busy,
      onClick: picture.remove,
    });
  }
  return items;
}

/** "Working" while the picture is being made, the error when it failed. Centred, under the art. */
export function PictureStatus({ picture }) {
  if (!picture.enabled) return null;
  return (
    <>
      {picture.busy && (
        <p className='pf-note' role='status'>
          <Trans>Working</Trans>
        </p>
      )}
      {picture.error && (
        <InlineNotice tone='error' className='pf-note'>
          {picture.error}
        </InlineNotice>
      )}
    </>
  );
}
