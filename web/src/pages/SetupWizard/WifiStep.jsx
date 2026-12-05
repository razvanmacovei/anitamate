import { useCallback, useContext, useEffect, useState } from 'preact/hooks';
import { Trans, useLingui } from '@lingui/react/macro';
import { msg } from '@lingui/core/macro';
import { ApiServiceContext } from '../../services/ApiService.js';
import { Field, Input } from '../../ui/Field.jsx';
import { TextLink } from '../../ui/Controls.jsx';
import { Glyph } from '../../ui/Glyph.jsx';
import { ListRow } from '../../ui/ListRow.jsx';
import { Caption, Links, Note, PasswordInput } from '../../ui/settings/parts.jsx';
import { InfoNote } from './InfoNote.jsx';

const OTHER = '\u0000other'; // can never collide with a real SSID
export const WPA_MIN_PASSWORD = 8;

const SCAN_ERRORS = {
  busy: msg`The machine is busy, try again in a moment.`,
  notAp: msg`Scanning only works while AnitaMate runs its own Wi-Fi network.`,
};

function signalLabel(rssi) {
  if (rssi >= -60) return msg`Strong`;
  if (rssi >= -72) return msg`Good`;
  return msg`Weak`;
}

const signalBars = rssi => (rssi >= -60 ? 3 : rssi >= -72 ? 2 : 1);

/** Signal as three small roast bars (spec 5.7); unlit bars in grad. */
// Three bars: cream when lit, `hair` when not; the strength is read out, not written.
function SignalBars({ rssi, label, secure, lockLabel }) {
  const lit = signalBars(rssi);
  return (
    <span className='text-latte inline-flex items-center gap-3'>
      <span className='sr-only'>{label}</span>
      {secure && <Glyph name='lock' size={18} strokeWidth={1.5} title={lockLabel} />}
      <svg width='17' height='14' viewBox='0 0 17 14' aria-hidden='true'>
        {[0, 1, 2].map(i => (
          <rect
            key={i}
            x={i * 6.5}
            y={9 - i * 4.5}
            width='3.5'
            height={5 + i * 4.5}
            rx='1'
            fill={i < lit ? 'var(--am-cream)' : 'var(--am-hair)'}
          />
        ))}
      </svg>
    </span>
  );
}

// A network is chosen and, for WPA, has a password of 8+ characters; skipping has its own button.
export function isWifiChoiceValid(wifi) {
  if (!wifi.ssid) return false;
  return !wifi.secure || wifi.password.length >= WPA_MIN_PASSWORD;
}

export function WifiStep({ wifi, onChange }) {
  const { t, i18n } = useLingui();
  const apiService = useContext(ApiServiceContext);
  const [networks, setNetworks] = useState(null);
  const [scanning, setScanning] = useState(false);
  const [error, setError] = useState(null);
  const [showPassword, setShowPassword] = useState(false);

  useEffect(() => {
    const id = apiService.on('evt:wifi:scan', event => {
      setScanning(false);
      // The firmware only joins networks with a password, so open ones are left out
      if (event.success) setNetworks((event.networks || []).filter(n => n.secure));
      else setError('failed');
    });
    return () => apiService.off('evt:wifi:scan', id);
  }, [apiService]);

  const scan = useCallback(async () => {
    setError(null);
    setScanning(true);
    try {
      const res = await apiService.request({ tp: 'req:wifi:scan' });
      if (!res.success) {
        setScanning(false);
        setError(res.error || 'failed');
      }
    } catch {
      setScanning(false);
      setError('failed');
    }
  }, [apiService]);

  useEffect(() => {
    scan();
  }, [scan]);

  const select = network => {
    if (network === OTHER) {
      onChange({ selected: OTHER, ssid: '', secure: true, password: '' });
    } else {
      onChange({
        selected: network.ssid,
        ssid: network.ssid,
        secure: network.secure,
        password: '',
      });
    }
  };

  const errorText =
    error && (SCAN_ERRORS[error] ? i18n._(SCAN_ERRORS[error]) : t`Scanning failed.`);
  const needsPassword = wifi.selected && wifi.secure;
  const tooShort = wifi.password.length > 0 && wifi.password.length < WPA_MIN_PASSWORD;

  return (
    <div>
      <Note className='mx-auto text-center text-balance'>
        <Trans>
          AnitaMate is running its own Wi-Fi network. Pick your home network so you can reach
          AnitaMate from any device. It connects when it restarts at the end of the setup.
        </Trans>
      </Note>

      <div className='mt-10 flex flex-col items-center gap-1 text-center'>
        <h2 className='font-display text-section text-cream m-0'>
          <Trans>Networks nearby</Trans>
        </h2>
        <TextLink disabled={scanning} onClick={scan}>
          {scanning ? t`Searching` : t`Search again`}
        </TextLink>
      </div>

      {errorText && (
        <InfoNote tone='warning' title={t`The search failed`}>
          {errorText}
        </InfoNote>
      )}
      {networks === null && scanning && (
        <Caption role='status' className='py-3 text-center'>
          {t`Searching for networks`}
        </Caption>
      )}

      <div role='radiogroup' aria-label={t`Networks nearby`} className='mt-2 pl-5'>
        {(networks || []).map(network => (
          <ListRow
            key={network.ssid}
            role='radio'
            aria-checked={wifi.selected === network.ssid ? 'true' : 'false'}
            selected={wifi.selected === network.ssid}
            onClick={() => select(network)}
            trailing={
              <SignalBars
                rssi={network.rssi}
                label={i18n._(signalLabel(network.rssi))}
                secure={network.secure}
                lockLabel={t`Needs a password`}
              />
            }
          >
            <span className='text-body text-cream block truncate'>{network.ssid}</span>
          </ListRow>
        ))}
        <ListRow
          role='radio'
          aria-checked={wifi.selected === OTHER ? 'true' : 'false'}
          selected={wifi.selected === OTHER}
          onClick={() => select(OTHER)}
        >
          <span className='text-body text-latte block'>
            <Trans>Another network</Trans>
          </span>
        </ListRow>
      </div>

      {wifi.selected === OTHER && (
        <Field label={t`Network name`}>
          {id => (
            <Input
              id={id}
              type='text'
              width={240}
              autoComplete='off'
              autoCapitalize='off'
              spellcheck={false}
              value={wifi.ssid}
              onInput={e => onChange({ ...wifi, ssid: e.currentTarget.value })}
            />
          )}
        </Field>
      )}

      {needsPassword && (
        <Field
          label={t`Password`}
          error={tooShort ? t`Wi-Fi passwords have at least ${WPA_MIN_PASSWORD} characters.` : null}
        >
          {(id, helpId) => (
            <PasswordInput
              id={id}
              aria-describedby={helpId}
              shown={showPassword}
              onToggle={() => setShowPassword(!showPassword)}
              showLabel={t`Show`}
              hideLabel={t`Hide`}
              width={200}
              value={wifi.password}
              onInput={e => onChange({ ...wifi, password: e.currentTarget.value })}
            />
          )}
        </Field>
      )}

      <Links className='mt-6'>
        <Caption className='text-center text-balance'>
          <Trans>
            Skip this to keep using the AnitaMate network. You can add your Wi-Fi later in the
            settings.
          </Trans>
        </Caption>
      </Links>
    </div>
  );
}
