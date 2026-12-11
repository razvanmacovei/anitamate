import './style.css';
import { I18nProvider } from '@lingui/react';
import { activateLocale, i18n } from './i18n.js';
import { isApp } from './app/platform.js';
import { hasConnected, initApp, onAppRendered } from './app/index.js';
import { activeMachine, showMachineSetup } from './app/machines.js';
import { checkSetup, setupNeeded } from './pages/SetupWizard/setupState.js';

if (import.meta.env.DEV) {
  // Dev-only Preact warnings; stripped from production builds.
  import('preact/debug');
}

import { render } from 'preact';
import { useEffect } from 'preact/hooks';
import { LocationProvider, Router, Route, ErrorBoundary, useLocation } from 'preact-iso';

import ApiService, { ApiServiceContext } from './services/ApiService.js';
import { AppShell } from './ui/shell/AppShell.jsx';

import { Settings } from './pages/Settings/index.jsx';
import { ProfileList } from './pages/ProfileList/index.jsx';
import { ProfileEdit } from './pages/ProfileEdit/index.jsx';
import { SetupWizard } from './pages/SetupWizard/index.jsx';

// The device serves the whole web app as one JS and one CSS file (the ESP32 runs out of RAM on
// many parallel requests), so pages are plain imports, not lazy chunks.

// The native app's own screens, loaded in boot() only when isApp (see app/appUi.js).
let appUi = null;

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

const ToProfiles = RedirectTo('/profiles');
const ToSystem = RedirectTo('/settings/system');
const ToBluetooth = RedirectTo('/settings/bluetooth');
const ToCalibration = RedirectTo('/settings/calibration');
const ToGeneral = RedirectTo('/settings/general');

export function App() {
  const machineKey = activeMachine.value?.id;
  useEffect(() => {
    checkSetup({ fresh: isApp });
  }, [machineKey]);

  if (isApp) {
    const { MachineSetup, ConnectionGate } = appUi;
    if (!activeMachine.value) return <MachineSetup mandatory />;
    if (!hasConnected.value) {
      return showMachineSetup.value ? <MachineSetup /> : <ConnectionGate />;
    }
  }

  return (
    <LocationProvider>
      <ApiServiceContext.Provider value={apiService}>
        {isApp && showMachineSetup.value && <appUi.MachineSetup />}
        <AppShell setup={setupNeeded.value} switcher={appUi?.MachineSwitcher}>
          <ErrorBoundary>
            {setupNeeded.value ? (
              <SetupWizard />
            ) : (
              <Router>
                <Route path='/' component={ToProfiles} />
                <Route path='/setup' component={SetupWizard} />
                <Route path='/profiles' component={ProfileList} />
                <Route path='/profiles/:id' component={ProfileEdit} />
                <Route path='/settings/:tab?' component={Settings} />
                {isApp && <Route path='/app-settings' component={appUi.AppSettings} />}
                {/* Legacy routes now live in settings tabs */}
                <Route path='/ota' component={ToSystem} />
                <Route path='/scales' component={ToBluetooth} />
                <Route path='/pidtune' component={ToCalibration} />
                <Route path='/dashboard-settings' component={ToGeneral} />
                {/* Removed pages (machine, shots) and unknown paths land on Profiles */}
                <Route default component={ToProfiles} />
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
  if (isApp) {
    await initApp();
    appUi = await import('./app/appUi.js');
  }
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
