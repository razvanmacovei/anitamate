import { useEffect, useState } from 'preact/hooks';
import { useQuery } from 'preact-fetching';
import { useLingui } from '@lingui/react/macro';
import { machine } from '../../services/ApiService.js';
import { useIsDesktop } from '../../ui/index.js';
import { BrewConfirmHost } from './BrewConfirmHost.jsx';
import { MachinePanel } from './MachinePanel.jsx';
import { ShotColumn } from './ShotColumn.jsx';
import { SmartDosePanel } from './SmartDosePanel.jsx';
import { StatusLines } from './StatusLines.jsx';
import { profileFacts } from './format.js';
import { useDashboardState } from './useDashboardState.js';
import {
  useFinishedStats,
  useLiveShot,
  useRecentShots,
  useSelectedProfile,
  useSteadySince,
} from './useShotData.js';

// One for "Last shot" plus three for "Earlier".
const RECENT = 4;

/**
 * The Machine dashboard (spec 5.3, mockups web-dashboard-desktop/phone): the instrument with the
 * live arcs on the left, the shot column on the right; stacked on phones.
 */
export function Home() {
  const { t } = useLingui();
  const ds = useDashboardState();
  const desk = useIsDesktop();
  const { connected, status, history } = machine.value;
  const [view, setView] = useState('brew'); // 'brew' | 'flush', inside the machine's Brew mode
  const [adjusting, setAdjusting] = useState(false);

  // Same cache key as useDashboardState, so this is one request.
  const { data: settings } = useQuery(
    'settings-cache',
    async () => (await fetch('/api/settings')).json(),
    { staleTime: 30000, refetchOnWindowFocus: false },
  );
  const flushDuration = Number.isFinite(Number(settings?.flushDuration))
    ? Number(settings.flushDuration)
    : null;

  const profile = useSelectedProfile(ds.selectedProfileId);
  const facts = profileFacts(profile);
  const live = useLiveShot({
    process: ds.processInfo,
    isBrewing: ds.isBrewing,
    history,
    statusTime: status.timestamp,
  });
  const stats = useFinishedStats(ds);
  const recent = useRecentShots(RECENT);
  const steadySince = useSteadySince(
    ds.currentTemperature,
    ds.targetTemperature,
    connected && ds.mode === 1,
  );

  // Adjusting ends whenever something else takes over the instrument.
  useEffect(() => {
    if (ds.mode !== 1 || ds.isActive || ds.isFinished) setAdjusting(false);
  }, [ds.mode, ds.isActive, ds.isFinished]);

  return (
    <div className='desk:grid desk:max-w-[1312px] desk:grid-cols-[minmax(0,1fr)_500px] desk:gap-x-14'>
      <h1 className='sr-only'>{t`Machine`}</h1>
      <BrewConfirmHost />
      <div className='desk:pt-[134px] flex min-w-0 flex-col items-center'>
        <MachinePanel
          ds={ds}
          desk={desk}
          connected={connected}
          view={view}
          setView={setView}
          adjusting={adjusting}
          setAdjusting={setAdjusting}
          brewTargetDuration={status.brewTargetDuration}
          facts={facts}
          flushDuration={flushDuration}
          stats={stats}
          systemState={status.system?.state}
        />
        <StatusLines
          className={desk ? 'mt-10' : 'mt-4'}
          ds={ds}
          connected={connected}
          adjusting={adjusting}
          steadySince={steadySince}
          activeScaleSource={status.activeScaleSource}
        />
        <SmartDosePanel
          dose={ds.smartDose}
          className={`w-full ${desk ? 'mt-14 max-w-[440px]' : 'mt-12'}`}
        />
      </div>
      <div className={`min-w-0 ${desk ? 'pt-[52px]' : 'mt-14'}`}>
        <ShotColumn
          ds={ds}
          desk={desk}
          live={live}
          recent={recent}
          profileName={ds.selectedProfile}
          dose={ds.smartDose?.doseIn}
        />
      </div>
    </div>
  );
}
