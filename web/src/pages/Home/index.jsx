import { useEffect, useState } from 'preact/hooks';
import { useQuery } from 'preact-fetching';
import { useLingui } from '@lingui/react/macro';
import { machine } from '../../services/ApiService.js';
import { useIsDesktop, useMediaQuery } from '../../ui/index.js';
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
 * live arcs on the left, the shot column on the right; stacked on phones and narrow desktops
 * (900 to 1099 px), where the shot column is centred under the instrument.
 */
export function Home() {
  const { t } = useLingui();
  const ds = useDashboardState();
  const desk = useIsDesktop();
  // Side by side once the instrument (R 250 from 1100 px, R 300 from 1320 px) and the shot column
  // both fit; below that they stack in one centred column.
  const split = useMediaQuery('(min-width: 1100px)');
  const roomy = useMediaQuery('(min-width: 1320px)');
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
    <div
      className={
        split
          ? `grid ${roomy ? 'grid-cols-[minmax(0,1fr)_460px] gap-x-14' : 'grid-cols-[minmax(0,1fr)_380px] gap-x-10'}`
          : ''
      }
    >
      <h1 className='sr-only'>{t`Machine`}</h1>
      <BrewConfirmHost />
      <div
        className={`flex min-w-0 flex-col items-center ${split ? 'pt-[134px]' : desk ? 'pt-6' : ''}`}
      >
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
      <div
        className={`min-w-0 ${split ? 'pt-[52px]' : desk ? 'max-w-text mx-auto mt-16' : 'mt-14'}`}
      >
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
