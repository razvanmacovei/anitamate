import { useCallback, useContext, useEffect, useState } from 'preact/hooks';
import { Trans, useLingui } from '@lingui/react/macro';
import { ApiServiceContext, machine } from '../../../services/ApiService.js';
import { downloadJson } from '../../../utils/download.js';
import { Field } from '../../../ui/Field.jsx';
import { Choice } from '../../../ui/Tabs.jsx';
import { Capsule, TextLink } from '../../../ui/Controls.jsx';
import { Dialog } from '../../../ui/Dialog.jsx';
import { Glyph } from '../../../ui/Glyph.jsx';
import { Numeral } from '../../../ui/Numeral.jsx';
import { Ruler } from '../../../ui/Ruler.jsx';
import { InlineNotice, Loading } from '../../../ui/States.jsx';
import { useIsDesktop } from '../../../ui/useMediaQuery.js';
import { Credits } from '../../../ui/shell/Credits.jsx';
import { Caption, Links, Note, Section } from '../../../ui/settings/parts.jsx';
import { PatchNotes } from '../PatchNotes.jsx';

const imageUrlToBase64 = async blob => {
  return new Promise((onSuccess, onError) => {
    try {
      const reader = new FileReader();
      reader.onload = function () {
        onSuccess(this.result);
      };
      reader.onerror = function () {
        onError(new Error('FileReader failed to read image blob.'));
      };
      reader.readAsDataURL(blob);
    } catch (e) {
      onError(e instanceof Error ? e : new Error(String(e)));
    }
  });
};

// A wire has no signal strength to grade; only BLE can be weak. 'ok' | 'weak' | 'bad'.
const linkQuality = (link, rssi) => {
  if (link === 'none') return 'bad';
  if (link !== 'ble') return 'ok';
  if (rssi < -90) return 'bad';
  if (rssi < -80) return 'weak';
  return 'ok';
};

/**
 * OTA progress (plan 7.5): the prototype's progress capsule (300 x 76, glass 10 % with a glass
 * 22 % fill, the percentage in Fraunces 36) centred in a Dialog that cannot be dismissed while
 * flashing. Once finished or failed it offers the way back.
 */
function OtaProgressDialog({ phase, progress, headless, onClose }) {
  const { t } = useLingui();
  const finished = phase === 4;
  const failed = phase === 5;
  const done = finished || failed;
  const getOtaPhaseText = p => {
    switch (p) {
      case 1:
        return headless ? t`Updating the headless firmware` : t`Updating the display firmware`;
      case 2:
        return headless
          ? t`Updating the headless file system`
          : t`Updating the display file system`;
      case 3:
        return t`Updating the controller firmware`;
      case 5:
        return t`The update failed`;
      default:
        return t`Update finished`;
    }
  };
  const percent = finished ? 100 : Math.max(0, Math.min(100, Number(progress) || 0));

  return (
    <Dialog
      open={phase > 0}
      onClose={done ? onClose : () => {}}
      dismissible={done}
      title={<span role='status'>{getOtaPhaseText(phase)}</span>}
    >
      <div className='flex flex-col items-center gap-6 text-center'>
        {failed ? (
          <InlineNotice tone='error'>
            <Trans>
              The update could not be completed and the device kept its current firmware. Check the
              network connection and start the update again.
            </Trans>
          </InlineNotice>
        ) : (
          <>
            <div
              role='progressbar'
              aria-valuemin={0}
              aria-valuemax={100}
              aria-valuenow={Math.round(percent)}
              aria-label={t`${percent} percent`}
              className='relative flex h-[76px] w-[300px] max-w-full items-center justify-center overflow-hidden rounded-full bg-[rgb(246_232_216/0.1)]'
            >
              <span
                aria-hidden='true'
                className='absolute inset-y-0 left-0 rounded-full bg-[rgb(246_232_216/0.22)] transition-[width] duration-500 ease-out motion-reduce:transition-none'
                style={{ width: `${percent}%` }}
              />
              <Numeral
                value={Math.round(percent)}
                unit='%'
                size={36}
                className='text-cream relative'
              />
            </div>
            {!finished && (
              <Note>
                <Trans>Keep the machine on and this page open.</Trans>
              </Note>
            )}
          </>
        )}
      </div>
      {done && (
        <div className='am-dialog__actions'>
          <Capsule href='/'>{t`Back to the machine`}</Capsule>
          <TextLink onClick={onClose}>{t`Close`}</TextLink>
        </div>
      )}
    </Dialog>
  );
}

function StorageField({ label, used, total, unit, divisor, percent, extra }) {
  const { t } = useLingui();
  const u = ((used || 0) / divisor).toFixed(1);
  const tot = (total / divisor).toFixed(1);
  return (
    <Field
      label={label}
      help={extra ? `${t`${u} of ${tot} ${unit} used`}, ${extra}` : t`${u} of ${tot} ${unit} used`}
    >
      <Numeral
        value={Number(percent) || 0}
        decimals={0}
        unit='%'
        className='text-figure text-cream'
      />
    </Field>
  );
}

function StorageAndMemorySection({ info }) {
  const { t } = useLingui();
  const heapUsed = info.heapTotal - info.heapFree || 0;
  const heapPct = info.heapTotal > 0 ? (heapUsed / info.heapTotal) * 100 : 0;
  const frag = (info.heapFree > 0 ? 100 - (info.heapLargest * 100) / info.heapFree : 0).toFixed(1);
  if ([info.spiffsTotal, info.sdTotal, info.heapTotal].every(v => v === undefined)) return null;
  return (
    <Section title={t`Storage and memory`}>
      {info.spiffsTotal !== undefined && (
        <StorageField
          label={t`Internal storage`}
          used={info.spiffsUsed}
          total={info.spiffsTotal}
          unit='KB'
          divisor={1024}
          percent={info.spiffsUsedPct}
        />
      )}
      {info.sdTotal !== undefined && (
        <StorageField
          label={t`SD card`}
          used={info.sdUsed}
          total={info.sdTotal}
          unit='MB'
          divisor={1024 * 1024}
          percent={info.sdUsedPct}
        />
      )}
      {info.heapTotal !== undefined && (
        <StorageField
          label={t`Memory`}
          used={heapUsed}
          total={info.heapTotal}
          unit='kB'
          divisor={1024}
          percent={heapPct}
          extra={t`fragmentation ${frag} %`}
        />
      )}
    </Section>
  );
}

function MaintenanceSection({
  downloadSupportData,
  onHistoryRebuild,
  rebuilding,
  rebuilt,
  rebuildProgress,
  onExport,
  onImport,
}) {
  const { t } = useLingui();
  const desk = useIsDesktop();
  const current = rebuildProgress.current;
  const total = rebuildProgress.total;
  const scanning =
    rebuildProgress.status === 'starting' ||
    rebuildProgress.status === 'scanning' ||
    rebuildProgress.total === 0;
  return (
    <Section title={t`Maintenance and support`}>
      <Field
        label={t`Settings file`}
        help={t`Back up these settings, or load them from a file. Loaded settings apply when you save.`}
      >
        <span className='flex gap-x-7'>
          <TextLink onClick={onExport}>{t`Export`}</TextLink>
          <TextLink onClick={onImport}>{t`Import`}</TextLink>
        </span>
      </Field>
      <Field label={t`Shot history`} help={t`Rebuilds the history index from the shot files`}>
        <TextLink onClick={onHistoryRebuild} disabled={rebuilding}>
          {rebuilding ? t`Rebuilding` : t`Rebuild`}
        </TextLink>
      </Field>
      {rebuilding && (
        <div className='flex flex-col items-center pb-3 text-center' role='status'>
          <Ruler
            value={total > 0 ? current / total : 0}
            width={desk ? 300 : 220}
            ticks={[]}
            target={false}
            ariaLabel={t`Rebuilding the shot history`}
          />
          <Caption className='mt-2'>
            {scanning ? t`Looking for shot files` : t`Processing shot file ${current} of ${total}`}
          </Caption>
        </div>
      )}
      {rebuilt && !rebuilding && (
        <Caption role='status' className='pb-3 text-center'>
          {t`The shot history was rebuilt.`}
        </Caption>
      )}
      <Field
        label={t`Support data`}
        help={t`Settings without passwords, versions and the crash dump, for a bug report`}
      >
        <TextLink onClick={downloadSupportData}>{t`Download`}</TextLink>
      </Field>
      <Field
        label={t`Setup wizard`}
        help={t`Walks through Wi-Fi, machine, plugins and the tests again`}
      >
        <TextLink href='/setup'>{t`Run it again`}</TextLink>
      </Field>
    </Section>
  );
}

function VersionField({ label, version, available, latest, disabled, onUpdate, updateLabel }) {
  const { t } = useLingui();
  return (
    <Field label={label} help={<span className='break-all'>{version || '-'}</span>}>
      {available ? (
        <Capsule kind='glass' disabled={disabled} onClick={onUpdate}>
          {updateLabel || t`Update to ${latest}`}
        </Capsule>
      ) : (
        <Caption>{t`Up to date`}</Caption>
      )}
    </Field>
  );
}

export function SystemTab({ onExport, onImport }) {
  const { t } = useLingui();
  const apiService = useContext(ApiServiceContext);
  const [isLoading, setIsLoading] = useState(true);
  const [submitting, setSubmitting] = useState(false);
  const [formData, setFormData] = useState({});
  const [phase, setPhase] = useState(0);
  const [progress, setProgress] = useState(0);
  const rssi = machine.value.status.rssi;
  // Firmware without the link field only ever talks BLE.
  const controllerLink = machine.value.status.controllerLink ?? 'ble';
  const lat = machine.value.status.lat;
  const rtx = machine.value.status.rtx;
  const headless = !!machine.value.capabilities.headless;

  const downloadSupportData = useCallback(async () => {
    try {
      const settingsResponse = await fetch(`/api/settings`);
      const data = await settingsResponse.json();
      delete data.wifiPassword;
      delete data.haPassword;
      const coredumpBlob = await fetch(`/api/core-dump`).then(r => r.blob());
      let coredump = await imageUrlToBase64(coredumpBlob);
      coredump = coredump.substring(coredump.indexOf('base64,') + 7);
      const supportFile = {
        settings: data,
        versions: formData,
        coredump,
      };
      const ts = Date.now();
      downloadJson(supportFile, `support-${ts}.dat`);
    } catch (e) {
      console.error('Error downloading support data:', e);
    }
  }, [formData]);

  useEffect(() => {
    const listenerId = apiService.on('res:ota-settings', msg => {
      setFormData(msg);
      setIsLoading(false);
      setSubmitting(false);
    });
    return () => {
      apiService.off('res:ota-settings', listenerId);
    };
  }, [apiService]);

  useEffect(() => {
    const listenerId = apiService.on('evt:ota-progress', msg => {
      setProgress(msg.progress);
      setPhase(msg.phase);
    });
    return () => {
      apiService.off('evt:ota-progress', listenerId);
    };
  }, [apiService]);

  const [rebuilding, setRebuilding] = useState(false);
  const [rebuilt, setRebuilt] = useState(false);
  const [rebuildProgress, setRebuildProgress] = useState({ total: 0, current: 0, status: '' });

  useEffect(() => {
    const listenerId = apiService.on('evt:history-rebuild-progress', msg => {
      setRebuildProgress({
        total: msg.total || 0,
        current: msg.current || 0,
        status: msg.status || '',
      });

      if (msg.status === 'completed' || msg.status === 'error') {
        setRebuilding(false);
        setRebuilt(msg.status === 'completed');
      }
    });
    return () => {
      apiService.off('evt:history-rebuild-progress', listenerId);
    };
  }, [apiService]);

  useEffect(() => {
    setTimeout(() => {
      apiService.send({ tp: 'req:ota-settings' });
    }, 500);
  }, [apiService]);

  // Saves the channel and asks the device to check that channel for updates.
  const checkChannel = useCallback(
    channel => {
      setSubmitting(true);
      setFormData(previous => ({ ...previous, channel }));
      apiService.send({ tp: 'req:ota-settings', update: true, channel });
    },
    [apiService],
  );

  const onUpdate = useCallback(
    component => {
      apiService.send({ tp: 'req:ota-start', cp: component });
    },
    [apiService],
  );

  const onHistoryRebuild = useCallback(async () => {
    setRebuilt(false);
    setRebuilding(true);
    setRebuildProgress({ total: 0, current: 0, status: 'starting' });
    apiService.send({ tp: 'req:history:rebuild' });
  }, [apiService]);

  const maintenance = (
    <MaintenanceSection
      downloadSupportData={downloadSupportData}
      onHistoryRebuild={onHistoryRebuild}
      rebuilding={rebuilding}
      rebuilt={rebuilt}
      rebuildProgress={rebuildProgress}
      onExport={onExport}
      onImport={onImport}
    />
  );

  const otaDialog = (
    <OtaProgressDialog
      phase={phase}
      progress={progress}
      headless={headless}
      onClose={() => setPhase(0)}
    />
  );

  if (isLoading) {
    return (
      <div className='desk:gap-12 flex flex-col gap-10'>
        <Section title={t`Version and updates`}>
          <Loading />
        </Section>
        {maintenance}
        {otaDialog}
      </div>
    );
  }

  const quality = linkQuality(controllerLink, rssi);
  const channel = formData.channel === 'nightly' ? 'nightly' : 'latest';
  const anyUpdate = formData.controllerUpdateAvailable || formData.displayUpdateAvailable;
  const bothUpdates = formData.controllerUpdateAvailable && formData.displayUpdateAvailable;

  return (
    <div className='desk:gap-12 flex flex-col gap-10'>
      <Section title={t`Version and updates`}>
        <Field
          label={t`Update channel`}
          help={submitting ? t`Checking for updates` : t`Nightly builds are newer and less tested`}
        >
          <Choice
            ariaLabel={t`Update channel`}
            value={channel}
            onChange={value => !submitting && checkChannel(value)}
            className='gap-[22px]'
            items={[
              {
                value: 'latest',
                label: t({ message: 'Stable', context: 'update channel' }),
                disabled: submitting,
              },
              {
                value: 'nightly',
                label: t({ message: 'Nightly', context: 'update channel' }),
                disabled: submitting,
              },
            ]}
          />
        </Field>
        <VersionField
          label={headless ? t`Headless firmware` : t`Display firmware`}
          version={formData.displayVersion}
          available={formData.displayUpdateAvailable}
          latest={formData.latestVersion}
          disabled={submitting}
          onUpdate={() => onUpdate('display')}
        />
        <VersionField
          label={t`Controller firmware`}
          version={formData.controllerVersion}
          available={formData.controllerUpdateAvailable}
          latest={formData.latestVersion}
          disabled={submitting}
          onUpdate={() => onUpdate('controller')}
        />
        <Links className='py-3'>
          {bothUpdates && (
            <TextLink tone='cream' disabled={submitting} onClick={() => onUpdate('both')}>
              {t`Update both`}
            </TextLink>
          )}
          <TextLink disabled={submitting} onClick={() => checkChannel(channel)}>
            {t`Check for updates`}
          </TextLink>
          <PatchNotes
            channel={formData.channel}
            // shortcut: when both are behind, the display wins even if the controller is older; both share one build.
            installedVersion={
              formData.displayUpdateAvailable || !formData.controllerUpdateAvailable
                ? formData.displayVersion
                : formData.controllerVersion
            }
            latestVersion={formData.latestVersion}
          />
        </Links>
        {anyUpdate && (
          <InlineNotice tone='warning' className='py-2'>
            <Trans>Export your profiles from the profiles page before updating the display.</Trans>
          </InlineNotice>
        )}
        <Field label={t`Hardware`}>
          <span className='text-body text-cream text-right'>{formData.hardware || '-'}</span>
        </Field>
        <Field
          label={t`Controller connection`}
          help={
            controllerLink === 'none'
              ? t`Not connected`
              : [
                  controllerLink === 'uart' ? t`Wired` : t`Bluetooth`,
                  controllerLink !== 'uart' && Number.isFinite(rssi) ? t`${rssi} dB` : null,
                  Number.isFinite(lat) ? t`roundtrip ${lat} ms` : null,
                  Number.isFinite(rtx) ? t`${rtx} resends` : null,
                ]
                  .filter(Boolean)
                  .join(', ')
          }
        >
          {quality === 'ok' ? (
            <span className='inline-flex items-center gap-2'>
              <span aria-hidden='true' className='bg-sage h-[7px] w-[7px] rounded-full' />
              <Caption>{t`Good`}</Caption>
            </span>
          ) : (
            <span
              className={`inline-flex items-center gap-1 ${quality === 'bad' ? 'text-honey' : 'text-latte'}`}
            >
              <Glyph name='alert' size={16} />
              <span className='text-small'>{quality === 'bad' ? t`No link` : t`Weak`}</span>
            </span>
          )}
        </Field>
      </Section>

      <StorageAndMemorySection info={formData} />

      {maintenance}

      <Credits className='border-hair border-t pt-10' />
      {otaDialog}
    </div>
  );
}
