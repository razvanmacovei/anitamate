import { useEffect, useState } from 'preact/hooks';
import { computed } from '@preact/signals';
import { machine, prefetchSettings } from '../../services/ApiService.js';
import { scaleModelName } from '../../utils/scaleModels.js';
import { computeWaterLevel } from '../../utils/waterLevel.js';

const connected = computed(() => machine.value.connected);
const status = computed(() => machine.value.status);

// "Eureka Precisa" reads as "Precisa" in the header (spec 5.2); brands without a model stay whole.
const BRANDS = /^(Eureka|Acaia|Bookoo|Timemore|Varia|DiFluid|Felicita)\s+/;

export function shortScaleName(bleName) {
  const model = scaleModelName(bleName);
  if (model) return model.replace(BRANDS, '');
  return bleName || null;
}

/**
 * Live header status, bound to the machine signal (spec 5.2):
 * - connected: false while the WebSocket is down ("Reconnecting")
 * - scale: { connected, name, weight } for a Bluetooth or hardware scale, null without one
 * - tank: { percent } with a calibrated level sensor, { low } with a tank switch, else null
 */
export function useHeaderStatus() {
  const s = status.value;
  const isConnected = connected.value;
  const source = s.activeScaleSource;
  const bluetooth = !!s.bluetoothConnected;
  const hardware = source === 'hardware';

  // The BLE scale's name is not in evt:status; ask once per connection.
  const [scaleName, setScaleName] = useState(null);
  useEffect(() => {
    if (!bluetooth) {
      setScaleName(null);
      return undefined;
    }
    let live = true;
    fetch('/api/scales/info')
      .then(res => (res.ok ? res.json() : null))
      .then(info => live && setScaleName(shortScaleName(info?.name)))
      .catch(() => {});
    return () => {
      live = false;
    };
  }, [bluetooth]);

  // Tank percentage needs the calibration from the settings (cached by ApiService).
  const [calibration, setCalibration] = useState(null);
  const albaLevel = !!s.albaWaterLevelAvailable;
  useEffect(() => {
    if (!albaLevel) return;
    prefetchSettings()
      .then(settings =>
        setCalibration({ empty: settings?.emptyTankDistance, full: settings?.fullTankDistance }),
      )
      .catch(() => {});
  }, [albaLevel]);

  let tank = null;
  if (albaLevel && calibration) {
    const percent = computeWaterLevel({ ...calibration, distance: s.tofDistance });
    if (percent !== null) tank = { percent: Math.round(percent) };
  } else if (s.hasTankLevel && s.tankLevelOK === false) {
    tank = { low: true };
  }

  const scale =
    bluetooth || hardware
      ? {
          connected: true,
          name: bluetooth ? scaleName : null,
          hardware: hardware && !bluetooth,
          weight: Number.isFinite(s.currentWeight) ? s.currentWeight : 0,
        }
      : null;

  return { connected: isConnected, scale, tank, update: !!s.update };
}
