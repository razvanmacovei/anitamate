import { useQuery } from 'preact-fetching';
import { useLingui } from '@lingui/react/macro';
import { machine } from '../../services/ApiService.js';
import { TextLink, useIsDesktop } from '../../ui/index.js';
import { BrewConfirmHost } from './BrewConfirmHost.jsx';
import { MachineStage } from './MachineStage.jsx';
import { ShotColumn } from './ShotColumn.jsx';
import { SmartDosePanel } from './SmartDosePanel.jsx';
import { useDashboardState } from './useDashboardState.js';
import { useFinishedStats, useLiveShot, useRecentShots } from './useShotData.js';
import './home.css';

/**
 * The Machine page (plan 7.1): the display's Stage, centred, then, scrolling, the last shot and
 * Smart Dose in the same centred column. No second column at any width.
 */
export function Home() {
  const { t } = useLingui();
  const ds = useDashboardState();
  const desk = useIsDesktop();
  const { connected, status, history } = machine.value;

  // Same cache key as useDashboardState, so this is one request.
  const { data: settings } = useQuery(
    'settings-cache',
    async () => (await fetch('/api/settings')).json(),
    { staleTime: 30000, refetchOnWindowFocus: false },
  );
  const flushDuration = Number.isFinite(Number(settings?.flushDuration))
    ? Number(settings.flushDuration)
    : null;

  const live = useLiveShot({
    process: ds.processInfo,
    isBrewing: ds.isBrewing,
    history,
    statusTime: status.timestamp,
  });
  const stats = useFinishedStats(ds);
  const recent = useRecentShots(1);

  return (
    <div className='hm-page'>
      <h1 className='sr-only'>{t`Machine`}</h1>
      <BrewConfirmHost />
      <MachineStage
        ds={{ ...ds, brewTargetDuration: status.brewTargetDuration }}
        connected={connected}
        systemState={status.system?.state}
        scaleSource={status.activeScaleSource}
        flushDuration={flushDuration}
        live={live}
      />
      {connected && ds.albaWaterLevelAvailable && ds.waterLevelPercent == null && (
        <p className='text-small text-latte mt-6 text-center'>
          {t`Set the tank distances in Settings to see the water level.`}{' '}
          <TextLink inline href='/settings/machine'>
            {t`Open Settings`}
          </TextLink>
        </p>
      )}
      <div className={desk ? 'mt-20' : 'mt-14'}>
        <ShotColumn ds={ds} desk={desk} live={live} recent={recent} stats={stats} />
      </div>
      <SmartDosePanel dose={ds.smartDose} className={desk ? 'mt-20' : 'mt-14'} />
    </div>
  );
}
