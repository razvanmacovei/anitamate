AnitaMate: Home Assistant and Bluetooth scale support (read-only research, no repo files changed)

Repo: /Users/razvanmac/Repositories/Personal/anitamate (HEAD 9851a82; rebrand commit 05fd2cb)

## 1. Home Assistant

### A. WebSocket API and the upstream HA integration (the best route, already works)
- The firmware serves a JSON WebSocket at `ws://<host>:80/ws` (src/display/plugins/WebSocketHandler.cpp). It sends `evt:status` frames and accepts `req:*` commands.
- mDNS (src/display/plugins/mDNSPlugin.cpp) still advertises `_http._tcp:80` and `_gaggimate._tcp:80` with TXT `version=<git ver>` and `type=espresso_machine`. The rebrand did not touch these service names. Only the hostname changed: `DEFAULT_MDNS_NAME` went from "gaggimate" to "anitamate" in src/display/core/constants.h, and it is a user setting (`Settings::getMdnsName`).
- Upstream integration github.com/gaggimate/ha-integration (domain `gaggimate`, HACS, last updated 2026-11-30, `iot_class: local_push`):
  - manifest.json has `"zeroconf": ["_gaggimate._tcp.local."]`, so HA will auto-discover AnitaMate.
  - In config_flow.py, the zeroconf step uses the mDNS hostname as unique_id, then opens `ws://host:port/ws` and waits for a frame with `tp == "evt:status"`. It does **not** check any device name, manufacturer or "GaggiMate" string. The only thing the rename affects is the manual-entry default, which is `gaggimate.local`. The owner has to type `anitamate.local` there.
  - entity.py hardcodes `manufacturer/model = "GaggiMate"` and the title "GaggiMate <host>". This is cosmetic, and the device can be renamed in HA.
  - Compatibility check: I compared every `req:/evt:/res:` message type in the integration with the strings in src/display. All of them exist in the firmware. Two only look missing (`req:history:list`, `res:profiles:list`): the firmware builds those dynamically (ShotHistoryPlugin.cpp:597, WebSocketHandler.cpp:292/332). The short status keys the integration reads (temps, pressure, weight, scale, warnings, grind targets `gtd/gtv`, OTA, cleaning) are all present. Conclusion: it should work against AnitaMate as-is. This is **unverified on real hardware**.
  - What the integration provides: sensors (temps, pressure, flow, weight, scale battery/connected, water level, phase, link RSSI…), binary sensors and warnings, switches (power, steam heater, flush, grind), numbers (target temp, grind targets), selects (mode, profile), buttons (brew start/stop, tare, backflush/descale), firmware update entities, shot events and a trim-history service.
  - The OTA update entity drives the firmware's own OTA, which now points at razvanmacovei/anitamate releases (WebUIPlugin.h RELEASE_URL). No conflict found.
- What the owner needs to do: in HACS, add the custom repository https://github.com/gaggimate/ha-integration (type Integration), install it and restart HA. Either accept the auto-discovered device (HA must be on the same L2/mDNS network) or go to Add Integration → GaggiMate and enter host `anitamate.local` (or the IP), port 80. No firmware change and no MQTT setup are needed.
- Unverified risk: AsyncWebSocket client limit (cleanupClients at WebSocketHandler.cpp:191, default max about 8). HA plus browser tabs share it.

### B. MQTT discovery (src/display/plugins/MQTTPlugin.cpp/.h, minimal and partly broken)
- Enabled by setting `ha_a`, with broker IP/port/user/pass/topic in `ha_i`, `ha_p` (1883), `ha_u`, `ha_pw`, `ha_t` (default "homeassistant") in Settings.h:568-573. The plugin is registered in Controller.cpp:103 and configured in web/src/pages/Settings/settingsForm.js.
- It publishes a single device-based discovery message to `<ha_t>/device/<MAC_with_underscores>/config`:
  - dev: ids/sn = MAC, name/mf/mdl = "AnitaMate" (renamed from GaggiMate in 05fd2cb). origin url is still gaggimate.eu.
  - Components:
    - `boiler` sensor, temperature, state `gaggimate/<mac>/boilers/0/temperature`
    - `boiler_target` sensor, state `.../boilers/0/targetTemperature`
    - `mode` with platform `text`, device_class "text", state `.../controller/mode`, value `mode_str`
- It also publishes `gaggimate/<mac>/controller/brew/state` ({"state":"brewing"/"not brewing"}), but no entity is declared for it.
- No command topics and no subscriptions, so it is read-only.
- Bugs and gaps:
  - (a) The `mode` component uses the MQTT `text` platform, which requires `command_topic`, and "text" is not a valid device_class. HA will most likely reject that component; it should be a `sensor`. This is inferred from HA MQTT docs, not tested.
  - (b) unique_ids ("boiler0Tmp", "mode") are not scoped to the MAC, so two machines would collide.
  - (c) It connects only on `controller:wifi:connect`, with 5 blocking retries of 1 s each. There is no reconnect when the broker drops or restarts, and discovery is not re-published when HA sends its `homeassistant/status` birth message.
  - (d) No availability/LWT.
  - (e) The client ID "AnitaMate" is fixed.
  - (f) Topics still use the `gaggimate/` prefix. Harmless, but inconsistent.
- Rename impact on MQTT: only cosmetic. The device id is the MAC, so an existing HA device is simply renamed.

### C. HomeKit (src/display/plugins/HomekitPlugin.cpp/.h)
- HomeSpan 1.9.1, port 8080, a single Thermostat accessory: current/target temp 0-160, and heat/off mapped to standby on/off. DEVICE_NAME is now "AnitaMate". Enabled by setting `hk`.
- HA can also pair with it through the HomeKit Device integration, but it only exposes a thermostat. It is inferior to option A.

## 2. Bluetooth scales

- Library: `https://github.com/gaggimate/esp-arduino-ble-scales#v1.0.7` (platformio.ini:69), built on NimBLE-Arduino ^1.4.0. The checked-out copy is at .pio/libdeps/display/esp-arduino-ble-scales (git HEAD 4e214ca "feat/dot-power-off"; I have not verified that this commit is v1.0.7).
- Plugin: src/display/plugins/BLEScalePlugin.cpp/.h (global `BLEScales`). Registered drivers and their name prefix matches (case-sensitive `find(...)==0`):
  - Acaia: ACAIA, PYXIS, LUNAR, PEARL, PROCH, UMBRA
  - Bookoo: BOOKOO_SC
  - Decent: "Decent Scale", EspressiScale
  - DiFluid: Microbalance, Mb
  - Eclair: ECLAIR-
  - **Eureka: CFS-9002, LSJ-001, or an empty name with manufacturer data containing "a6bc" or starting with "042"**
  - Felicita: FELICITA
  - Timemore: "Timemore Scale"
  - Varia: VARIA AKU, Varia AKU, AKU MINI SCALE, AKU SCALE
  - WeighMyBru
  - myscale: blackcoffee, my_scale, MY_SCALE
  - Timemore Dot: TIMEMORE_Dot, tes017, plus a Basic 3 link
- Connection flow:
  - A continuous async scan runs while the machine is out of standby, restarted every 60 s (SCAN_REFRESH_MS). A UI scan window lasts 5 s and emits `scale:scan:complete`.
  - The saved address is in setting savedScale/savedScaleName. Once it shows up in the scan results it auto-connects, and the factory picks a driver via `handles()`.
  - It emits `scale:connect:success`, `scale:connect:error` (reasons unsupported, connect_failed, not_found) and `scale:disconnect`.
  - On standby it calls `shutdown()` on the scale and disconnects. A lost connection drops the scale and goes back to scanning.
  - `forget()` clears the saved scale.
- Weight: driver callback → `onMeasurement` (rate-limited to 10 ms, range -1000..10000 g) → `Controller::onVolumetricMeasurement(v, BLUETOOTH)` (Controller.cpp:1460). Native flow is re-emitted as `controller:volumetric-measurement:scale-flow:change` when the driver has it (Bookoo). Battery is polled at 1 Hz and emits `scale:battery:change` on change.
- Tare: a double tare 50 ms apart on `controller:brew:prestart` and `controller:grind:start`. `tare()` reuses the same path. Exposed over WS `req:scale:tare`, which the HA integration also uses.
- Timer: `stopTimer()` on brew end, only for drivers with `hasTimerControl()` (Bookoo).
- Brew by weight:
  - `isVolumetricAvailable()` = BT scale healthy, or hardware scale, or flow estimation (dimming) (Controller.cpp:807).
  - BrewProcess (core/process/BrewProcess.h:31-93) uses VolumetricRateCalculator, a linear fit over PREDICTIVE_TIME (core/predictive.h). It predicts the added weight as rate × brewDelay, clamped to 0..8 g, and stops early.
  - brewDelay self-adjusts from overshoot after each shot (`getOvershootAdjustMillis`).
  - If the BT scale goes stale mid-brew, it falls back to FLOW_ESTIMATION (Controller.cpp:1478-1498).
- **Eureka Precisa: already supported** (scales/eureka.h/.cpp). Its protocol matches Crema's driver (/Users/razvanmac/Repositories/Crema/crema/src/scales/drivers.ts:82-105): service FFF0, notify FFF1, command FFF2, name /^(CFS-9002|LSJ-001)/, weight = bytes[7..8] LE in tenths of a gram with byte 6 as the sign, tare `aa 02 31 31` sent write-without-response. Differences from Crema:
  1. The firmware tare sends **6 bytes** (`aa 02 31 31 00 00`, because `uint8_t payload[6]`). Crema sends 4, and Crema's 4-byte version was live-tested on Precisa firmware 4.0.6. I have not verified whether the trailing zeros matter.
  2. The firmware parser requires ≥11 bytes and does no header or length validation. It clears the whole buffer after every parse, so fragmented or concatenated packets can misread or drop. It also subscribes to FFF2 notifications into the same buffer. Crema needs ≥9 bytes, per notification.
  3. No timer control. Crema has stop 0x34 and reset 0x35; start 0x33 is ignored by the scale.
  4. No battery level reported.
  5. The firmware name match is case-sensitive. Crema's is case-insensitive.
  6. `update()` is a no-op heartbeat. Reconnection relies on the plugin rescanning.
- Crema vs firmware coverage:
  - Only in Crema: Hiroia Jimmy, Atomax Skale, WeighMaster/Mantabrew, Futula/Lefu, Smartchef.
  - Only in firmware: Eclair, Timemore Dot, Acaia Umbra.
  - Both: Eureka, Acaia, Decent/Espressi, Felicita, Bookoo, Timemore (Basic 3 via dot.h), Varia AKU, DiFluid, Blackcoffee/my_scale, WeighMyBru.

## 3. Gap list with effort

### Home Assistant (goal: add the espresso machine in HA)
1. Nothing is required in firmware. Install the upstream HACS integration and use host anitamate.local, or rely on zeroconf. **None / small**: a README section for the owner.
2. Verify on hardware: discovery, connection, entities, and the WS client limit with HA plus web UI open. **Small**.
3. Optional AnitaMate branding: fork ha-integration and change manufacturer/model/title strings, the `gaggimate.local` default and the brand icons. Keep the `_gaggimate._tcp` service so upstream syncing stays easy. **Small**.
4. Optional: fix the MQTT path for users without the integration:
   - change `mode` to a sensor
   - MAC-scoped unique_ids
   - reconnect loop with discovery re-sent on the HA birth message
   - LWT/availability
   - entities for brew state, pressure, weight and scale
   - command topics for power/standby, target temp, mode, tare and profile
   
   **Medium**. Leaving it as-is means HA sees at most two temperature sensors.
5. Optional: the web UI redesign should keep `/ws` and the message names stable, because the HA integration depends on them. **Constraint, no effort**.

### Eureka Precisa
1. Already supported. Pair it from the web or screen scale picker. Hardware verification needed. **Small**.
2. Harden the driver (patch in a fork of esp-arduino-ble-scales or a local override in lib/):
   - send the 4-byte tare
   - check the 0xAA header, require ≥9 bytes, parse per notification
   - stop subscribing FFF2 into the weight buffer
   - case-insensitive match
   
   **Small**.
3. Timer stop/reset at brew start/end via `hasTimerControl()` and stopTimer/resetTimer (0x34/0x35), matching Crema. **Small**.
4. Battery level if the packet carries it. Unknown in both codebases. **Small to medium** (needs protocol capture).
5. Port the Crema-only drivers (Jimmy, Skale, WeighMaster, Lefu, Smartchef) into the C++ lib. **Medium**, about a small task each.

Scratch files (downloaded HA integration sources, message diff) are in /private/tmp/claude-501/s/319674302753/scratchpad/research/.