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
import { TextLink } from '../Controls.jsx';
import { InlineNotice } from '../States.jsx';

const sdCard = computed(() => !!machine.value.capabilities.sdCard);

/**
 * Profile pictures live on the SD card (legacy ProfileImageUpload): upload a file, draw one from
 * the saved profile, or remove it. Without an SD card there is nothing to show.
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

/** The 96 px round picture left of the profile name (spec 5.4). */
export function PictureDisc({ picture }) {
  const { t } = useLingui();
  if (!picture.enabled || !picture.preview) return null;
  return (
    <img
      src={picture.preview}
      alt={t`Profile image`}
      width={96}
      height={96}
      className='desk:size-24 size-16 flex-none rounded-full object-cover'
    />
  );
}

/** The link row under the description: add or replace, draw one, remove. */
export function PictureLinks({ picture, profileId }) {
  const { t } = useLingui();
  if (!picture.enabled) return null;
  if (!profileId) {
    return (
      <p className='text-caption text-roast font-medium'>
        <Trans>Save the profile first to add a picture.</Trans>
      </p>
    );
  }
  return (
    <div>
      <input
        ref={picture.input}
        type='file'
        accept={ACCEPTED_IMAGE_TYPES.join(',')}
        className='hidden'
        aria-label={t`Profile image`}
        onChange={picture.onFile}
      />
      <div className='flex flex-wrap items-baseline gap-x-[22px] gap-y-2'>
        <TextLink onClick={picture.pick} disabled={picture.busy}>
          {picture.preview ? t`Replace the picture` : t`Add a picture`}
        </TextLink>
        <TextLink onClick={picture.generate} disabled={picture.busy}>
          <Trans>Draw one from the profile</Trans>
        </TextLink>
        {picture.preview && (
          <TextLink tone='rust' onClick={picture.remove} disabled={picture.busy}>
            <Trans>Remove the picture</Trans>
          </TextLink>
        )}
        {picture.busy && (
          <span className='text-caption text-roast' role='status'>
            <Trans>Working</Trans>
          </span>
        )}
      </div>
      {picture.error && (
        <InlineNotice tone='error' className='mt-3'>
          {picture.error}
        </InlineNotice>
      )}
    </div>
  );
}
