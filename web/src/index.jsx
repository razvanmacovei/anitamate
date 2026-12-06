import './style.css';
import { I18nProvider } from '@lingui/react';
import { activateLocale, i18n } from './i18n.js';
import { isApp } from './app/platform.js';
import { hasConnected, initApp, onAppRendered } from './app/index.js';
import { ConnectionGate } from './app/ConnectionGate.jsx';
import { activeMachine, showMachineSetup } from './app/machines.js';
import { MachineSetup } from './app/MachineSetup.jsx';
import { checkSetup, setupNeeded } from './pages/SetupWizard/setupState.js';

if (import.meta.env.DEV) {
  // Dev-only Preact warnings; stripped from production builds.
  import('preact/debug');
}

import { render } from 'preact';
import { useEffect } from 'preact/hooks';
import { LocationProvider, Router, Route, ErrorBoundary, useLocation } from 'preact-iso';
import lazy from 'preact-iso/lazy';

import ApiService, { ApiServiceContext } from './services/ApiService.js';
import { AppShell } from './ui/shell/AppShell.jsx';

// Each page lazy-loads as its own Vite chunk so the initial bundle stays small.
// Chart.js, FontAwesome icon sets, and the analyzer/statistics views are too
// large to ship up-front on the ESP32's slow WiFi pipe.
const Home = lazy(() => import('./pages/Home/index.jsx').then(m => m.Home));
const NotFound = lazy(() => import('./pages/_404.jsx').then(m => m.NotFound));
const Settings = lazy(() => import('./pages/Settings/index.jsx').then(m => m.Settings));
const ProfileList = lazy(() => import('./pages/ProfileList/index.jsx').then(m => m.ProfileList));
const ProfileEdit = lazy(() => import('./pages/ProfileEdit/index.jsx').then(m => m.ProfileEdit));
const ShotHistory = lazy(() => import('./pages/ShotHistory/index.jsx').then(m => m.ShotHistory));
const ShotAnalyzer = lazy(() => import('./pages/ShotAnalyzer/index.jsx').then(m => m.ShotAnalyzer));
const StatisticsPage = lazy(() =>
  import('./pages/Statistics/index.jsx').then(m => m.StatisticsPage),
);
// PURE lets the firmware build drop this app-only page entirely.
const AppSettings = /* @__PURE__ */ lazy(() =>
  import('./app/AppSettings.jsx').then(m => m.AppSettings),
);
const SetupWizard = lazy(() => import('./pages/SetupWizard/index.jsx').then(m => m.SetupWizard));

// Created in boot() so the app knows which machine to connect to first.
let apiService;

const RedirectTo = to =>
  function Redirect() {
    const loc = useLocation();
    useEffect(() => {
      loc.route(to, true);
    }, [loc]);
    return null;
  };

// Dev-only gallery of the src/ui primitives, for building pages. Not in production bundles.
const UiGallery = import.meta.env.DEV
  ? lazy(() => import('./ui/Gallery.jsx').then(m => m.Gallery))
  : null;

export function App() {
  const machineKey = activeMachine.value?.id;
  useEffect(() => {
    checkSetup({ fresh: isApp });
  }, [machineKey]);

  if (isApp && !activeMachine.value) return <MachineSetup mandatory />;
  if (isApp && !hasConnected.value) {
    return showMachineSetup.value ? <MachineSetup /> : <ConnectionGate />;
  }

  return (
    <LocationProvider>
      <ApiServiceContext.Provider value={apiService}>
        {isApp && showMachineSetup.value && <MachineSetup />}
        <AppShell setup={setupNeeded.value}>
          <ErrorBoundary>
            {setupNeeded.value ? (
              <SetupWizard />
            ) : (
              <Router>
                <Route path='/' component={Home} />
                <Route path='/setup' component={SetupWizard} />
                <Route path='/profiles' component={ProfileList} />
                <Route path='/profiles/:id' component={ProfileEdit} />
                <Route path='/settings/:tab?' component={Settings} />
                {isApp && <Route path='/app-settings' component={AppSettings} />}
                {/* Legacy routes now live in settings tabs */}
                <Route path='/ota' component={RedirectTo('/settings/system')} />
                <Route path='/scales' component={RedirectTo('/settings/bluetooth')} />
                <Route path='/pidtune' component={RedirectTo('/settings/calibration')} />
                {/* The new dashboard has no layout options; keep old bookmarks working */}
                <Route path='/dashboard-settings' component={RedirectTo('/settings/general')} />
                <Route path='/history' component={ShotHistory} />
                <Route path='/analyzer' component={ShotAnalyzer} />
                <Route path='/statistics' component={StatisticsPage} />
                <Route path='/statistics/:sourceAlias/:profileName' component={StatisticsPage} />
                {/* deep-link route (source & ID) */}
                <Route path='/analyzer/:source/:id' component={ShotAnalyzer} />
                {UiGallery && <Route path='/_ui' component={UiGallery} />}
                <Route default component={NotFound} />
              </Router>
            )}
          </ErrorBoundary>
        </AppShell>
      </ApiServiceContext.Provider>
    </LocationProvider>
  );
}

async function boot() {
  // iOS Safari applies :active (the press feedback) only once a touchstart listener exists.
  document.addEventListener('touchstart', () => {}, { passive: true });
  if (isApp) await initApp();
  apiService = new ApiService();
  apiService.connect();
  await activateLocale();
  render(
    <I18nProvider i18n={i18n}>
      <App />
    </I18nProvider>,
    document.getElementById('app'),
  );
  if (isApp) onAppRendered(apiService);
}

boot();
