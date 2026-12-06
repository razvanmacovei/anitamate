import { useState, useEffect, useCallback, useRef } from 'preact/hooks';
import { useQuery } from 'preact-fetching';
import { Trans, useLingui } from '@lingui/react/macro';
import { msg } from '@lingui/core/macro';
import { machine, updateScaleState } from '../../../services/ApiService.js';
import { scaleModelName } from '../../../utils/scaleModels.js';
import { Field, Select } from '../../../ui/Field.jsx';
import { Capsule, TextLink } from '../../../ui/Controls.jsx';
import { Glyph } from '../../../ui/Glyph.jsx';
import { ListRow } from '../../../ui/ListRow.jsx';
import { Numeral } from '../../../ui/Numeral.jsx';
import { EmptyState, ErrorState, InlineNotice, Loading } from '../../../ui/States.jsx';
import { Caption, Links, Section } from '../../../ui/settings/parts.jsx';

const DISCONNECT_BANNER_MS = 60000;
const CONNECT_PENDING_MS = 15000;

const CONNECT_ERROR_MESSAGES = {
  not_found: msg`The scale wasn't found. Make sure it's switched on and nearby, then scan again.`,
  connect_failed: msg`The scale was found, but the Bluetooth connection failed. Try again or restart the scale.`,
  unsupported: msg`This scale model couldn't be set up.`,
  request_failed: msg`AnitaMate didn't accept the request. Check the connection and try again.`,
};

async function fetchJson(url, options) {
  const response = await fetch(url, options);
  if (!response.ok) {
    throw new Error(`HTTP ${response.status}`);
  }
  return response.json();
}

/** Preferred source when both a built-in and a Bluetooth scale exist. Part of the settings form. */
export function ScaleSourceSection({ form, set }) {
  const { t } = useLingui();
  return (
    <Section title={t`Scale source`}>
      <Field
        label={t`Preferred scale`}
        help={t`Which scale to use when both the built-in and a Bluetooth scale are available`}
      >
        {(id, helpId) => (
          <Select
            id={id}
            name='preferredScaleSource'
            aria-describedby={helpId}
            width={240}
            value={form.preferredScaleSource || 'auto'}
            onChange={e => set('preferredScaleSource', e.currentTarget.value)}
          >
            <option value='auto'>{t`Bluetooth when connected`}</option>
            <option value='hardware'>{t`Built-in scale`}</option>
            <option value='bluetooth'>{t`Bluetooth scale`}</option>
          </Select>
        )}
      </Field>
    </Section>
  );
}

export function BluetoothTab() {
  const { t, i18n } = useLingui();
  const [key, setKey] = useState(0);
  const [scaleData, setScaleData] = useState([]);
  const [connectingUuid, setConnectingUuid] = useState(null);
  const [forgettingUuid, setForgettingUuid] = useState(null);
  const mode = machine.value.status.mode;
  const { scanning: isScanning, connectError, disconnected } = machine.value.scale;

  useEffect(() => {
    const intervalHandle = setInterval(() => {
      setKey(Date.now().valueOf());
    }, 10000);

    return () => clearInterval(intervalHandle);
  }, []);

  const {
    isLoading,
    isError,
    data: fetchedScales = [],
  } = useQuery(`scales-${key}`, () => fetchJson('/api/scales/list'));

  const {
    isLoading: isInfoLoading,
    isError: isInfoError,
    data: connectedScale,
  } = useQuery(`scale-info-${key}`, () => fetchJson('/api/scales/info'));

  useEffect(() => {
    if (!connectedScale) {
      return;
    }
    if (connectedScale.connected) {
      setScaleData([{ ...connectedScale, saved: true }]);
      return;
    }
    const saved = connectedScale.saved;
    const scales = fetchedScales.map(scale => ({ ...scale, saved: scale.uuid === saved }));
    if (saved && !scales.some(scale => scale.saved)) {
      // Saved but not advertising: keep it listed so it can still be forgotten.
      scales.push({
        uuid: saved,
        name: connectedScale.savedName || '',
        saved: true,
        outOfRange: true,
      });
    }
    scales.sort((a, b) => Number(b.saved) - Number(a.saved));
    setScaleData(scales);
  }, [connectedScale, fetchedScales]);

  // Refresh the list as soon as the firmware closes the scan window.
  const wasScanning = useRef(isScanning);
  useEffect(() => {
    if (wasScanning.current && !isScanning) {
      setKey(Date.now().valueOf());
    }
    wasScanning.current = isScanning;
  }, [isScanning]);

  // A connect attempt ends with a success/error event; also clear a stale one in case neither arrives.
  useEffect(() => {
    if (connectedScale?.connected || connectError) {
      setConnectingUuid(null);
    }
  }, [connectedScale, connectError]);
  useEffect(() => {
    if (!connectingUuid) {
      return undefined;
    }
    const handle = setTimeout(() => {
      setConnectingUuid(null);
      setKey(Date.now().valueOf());
    }, CONNECT_PENDING_MS);
    return () => clearTimeout(handle);
  }, [connectingUuid]);

  // The scale reconnected: the disconnect notice no longer applies.
  useEffect(() => {
    if (connectedScale?.connected && disconnected) {
      updateScaleState({ disconnected: null });
    }
  }, [connectedScale, disconnected]);

  useEffect(() => {
    if (!disconnected) {
      return undefined;
    }
    const remaining = Math.max(0, disconnected.at + DISCONNECT_BANNER_MS - Date.now());
    const handle = setTimeout(() => updateScaleState({ disconnected: null }), remaining);
    return () => clearTimeout(handle);
  }, [disconnected]);

  // Nothing to act on in standby; the scale is powered off on purpose.
  useEffect(() => {
    if (mode === 0) {
      updateScaleState({ connectError: null, disconnected: null });
      setConnectingUuid(null);
    }
  }, [mode]);

  const onScan = useCallback(async () => {
    updateScaleState({ scanning: true, connectError: null });
    try {
      await fetchJson('/api/scales/scan', { method: 'post' });
    } catch (error) {
      console.error('Scan failed:', error);
      updateScaleState({
        scanning: false,
        connectError: { address: null, reason: 'request_failed', at: Date.now() },
      });
    }
  }, []);

  const onConnect = useCallback(async uuid => {
    setConnectingUuid(uuid);
    updateScaleState({ connectError: null });
    try {
      const data = new FormData();
      data.append('uuid', uuid);
      await fetchJson('/api/scales/connect', { method: 'post', body: data });
      setKey(Date.now().valueOf());
    } catch (error) {
      console.error('Connection failed:', error);
      updateScaleState({
        connectError: { address: uuid, reason: 'request_failed', at: Date.now() },
      });
    }
  }, []);

  const onForget = useCallback(async uuid => {
    setForgettingUuid(uuid);
    updateScaleState({ connectError: null, disconnected: null });
    try {
      await fetchJson('/api/scales/forget', { method: 'post' });
      // The plugin forgets on its next loop tick; refresh just after.
      setTimeout(() => {
        setForgettingUuid(null);
        setKey(Date.now().valueOf());
      }, 500);
    } catch (error) {
      console.error('Forget failed:', error);
      setForgettingUuid(null);
    }
  }, []);

  const loading = isLoading || isInfoLoading;
  const errorAddress = connectError?.address;
  const errorMessage = CONNECT_ERROR_MESSAGES[connectError?.reason];
  const scaleName =
    (disconnected && (scaleModelName(disconnected.name) || disconnected.name)) || t`The scale`;
  const scanning = mode > 0 && isScanning;

  return (
    <Section
      title={t`Bluetooth scales`}
      help={t`Scan for scales near the machine to connect one. The list refreshes every 10 seconds.`}
    >
      {mode > 0 && connectError && (
        <div className='flex flex-col items-center gap-2 py-2 text-center'>
          <InlineNotice tone='error'>
            {errorAddress ? t`Could not connect to ${errorAddress}.` : t`The scan failed.`}{' '}
            {errorMessage ? i18n._(errorMessage) : t`Connecting to the scale failed.`}
          </InlineNotice>
          <TextLink onClick={() => updateScaleState({ connectError: null })}>{t`Dismiss`}</TextLink>
        </div>
      )}
      {mode > 0 && disconnected && (
        <div className='flex flex-col items-center gap-2 py-2 text-center'>
          <InlineNotice tone='warning'>
            {t`${scaleName} disconnected.`}{' '}
            {t`AnitaMate reconnects once the scale is switched on and in range.`}
          </InlineNotice>
          <TextLink onClick={() => updateScaleState({ disconnected: null })}>{t`Dismiss`}</TextLink>
        </div>
      )}

      {mode === 0 ? (
        <EmptyState title={t`AnitaMate is in standby`}>
          <Trans>Wake it up to use Bluetooth scales.</Trans>
        </EmptyState>
      ) : loading && !scaleData.length ? (
        <Loading />
      ) : isError || isInfoError ? (
        <ErrorState
          title={t`The scales could not be loaded`}
          action={<TextLink onClick={() => setKey(Date.now().valueOf())}>{t`Try again`}</TextLink>}
        >
          <Trans>Check the connection to the machine.</Trans>
        </ErrorState>
      ) : scaleData.length === 0 ? (
        <EmptyState title={t`No scales found`}>
          <Trans>Switch the scale on, keep it near the machine and scan.</Trans>
        </EmptyState>
      ) : (
        <ul className='m-0 mt-2 list-none p-0'>
          {scaleData.map(scale => (
            <li key={scale.uuid}>
              <ScaleRow
                scale={scale}
                connectingUuid={connectingUuid}
                forgettingUuid={forgettingUuid}
                onConnect={onConnect}
                onForget={onForget}
              />
            </li>
          ))}
        </ul>
      )}

      <Links className='pt-8 pb-2'>
        <Capsule kind='glass' onClick={onScan} disabled={isScanning || mode === 0}>
          {scanning ? t`Scanning` : t`Scan`}
        </Capsule>
      </Links>
      {scanning && (
        <Caption role='status' className='pb-2 text-center'>
          {t`Looking for scales nearby`}
        </Caption>
      )}
    </Section>
  );
}

/**
 * One scale. The saved or connected one is the centre of the tab: its name in Fraunces, centred,
 * with a sage dot when connected, the facts in latte under it and the words below. Scales found by
 * a scan are plain rows with "Connect" on the right.
 */
function ScaleRow({ scale, connectingUuid, forgettingUuid, onConnect, onForget }) {
  const { t } = useLingui();
  const model = scaleModelName(scale.name);
  const name = model || scale.name || (scale.saved ? t`Saved scale` : t`Unknown scale`);
  const battery =
    scale.connected && scale.hasBattery && typeof scale.battery === 'number' ? scale.battery : null;
  const state = scale.connected
    ? t({ message: 'Connected', context: 'scale state' })
    : scale.outOfRange
      ? t`Not in range. Switch it on to reconnect.`
      : scale.saved
        ? t({ message: 'Saved', context: 'scale state' })
        : null;
  const detail = model ? scale.name : scale.uuid;

  const connect = !scale.connected && !scale.outOfRange && (
    <TextLink
      tone='cream'
      onClick={() => onConnect(scale.uuid)}
      disabled={!!connectingUuid || !!forgettingUuid}
    >
      {connectingUuid === scale.uuid ? t`Connecting` : t`Connect`}
    </TextLink>
  );

  if (!scale.saved) {
    return (
      <ListRow trailing={connect}>
        <span className='text-body text-cream block truncate'>{name}</span>
        <span className='text-small text-latte block break-all'>{detail}</span>
      </ListRow>
    );
  }

  return (
    <div className='flex flex-col items-center pt-2 pb-6 text-center'>
      <span className='inline-flex items-center gap-3'>
        {scale.connected && (
          <span className='bg-sage h-[7px] w-[7px] flex-none rounded-full' aria-hidden='true' />
        )}
        <span className='font-display text-section text-cream'>{name}</span>
      </span>
      <span className='text-small text-latte mt-2 break-all'>{detail}</span>
      {(state || battery !== null) && (
        <span className='text-small text-latte mt-1 flex flex-wrap items-baseline justify-center gap-x-3'>
          {state && <span>{state}</span>}
          {battery !== null && (
            <span className='inline-flex items-baseline gap-1'>
              {battery <= 9 && <Glyph name='alert' size={16} className='text-honey self-center' />}
              <span className='sr-only'>{t`Battery`}</span>
              <Numeral value={battery} unit='%' className='text-figure-sm text-cream' />
            </span>
          )}
        </span>
      )}
      <Links className='mt-4'>
        {connect}
        <TextLink tone='danger' onClick={() => onForget(scale.uuid)} disabled={!!forgettingUuid}>
          {forgettingUuid === scale.uuid ? t`Forgetting` : t`Forget`}
        </TextLink>
      </Links>
    </div>
  );
}
