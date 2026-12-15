// Hand-made ViewModels for every v3 screen state of the Anita UI, named like the prototype's presets
// (docs/design/v2/prototype, PRESETS), so `--screen <state> --screenshot out.bmp` renders the same picture on every
// run and can be compared with the prototype's render of the same state.
#ifndef ANITA_LEGACY_UI
#include "AnitaPreview.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <display/ui/anita/AnitaUI.h>
#include <string>

using namespace anita;

namespace anita_preview {

namespace {

constexpr int MODE_STANDBY = 0, MODE_BREW = 1, MODE_STEAM = 2, MODE_WATER = 3, MODE_GRIND = 4;

void setProfile(ProfileVM &p, const char *name, float temp, float weight, float time) {
    p.valid = true;
    copyText(p.id, name);
    copyText(p.name, name);
    p.temperature = temp;
    p.targetWeight = weight;
    p.volumetric = weight > 0;
    p.durationS = time;
    p.dose = 18.0f;
    p.mainPressure = 9.0f;
    p.phaseCount = 3;
    // round 13: the graph's curve, a preinfusion at 3 bar for 8 s, a 4 s ramp, then 9 bar to the end
    const float ct[] = {0, 0, 8, 12, time}, cp[] = {0, 3, 3, 9, 9};
    p.curvePoints = 5;
    for (int i = 0; i < 5; i++) {
        p.curveT[i] = ct[i];
        p.curveP[i] = cp[i];
    }
    p.expectedS = time;
    p.peakP = 9;
    p.peakT = 12;
}

// A ready machine on the brew screen with a scale: the base of every state (prototype base()).
ViewModel base() {
    ViewModel vm;
    SystemVM &s = vm.system;
    s.state = SystemState::Ready;
    s.mode = MODE_BREW;
    s.controllerConnected = true;
    s.wifi = true;
    s.pressureAvailable = true;
    s.volumetricAvailable = true;
    s.scaleAvailable = true;
    s.scaleConnected = true;
    s.clock24h = true;
    copyText(s.time, "7:42");
    copyText(s.date, "Sun 6 Dec");
    copyText(s.ip, "192.168.1.42");
    copyText(s.network, "Home Wi-Fi");
    copyText(s.hostname, "anitamate.local");
    copyText(s.qrContent, "http://anitamate.local/");
    copyText(s.displayVersion, "1.7.0");
    copyText(s.controllerVersion, "1.6.2");
    vm.boiler.currentTemp = 93.0f;
    vm.boiler.targetTemp = 93.0f;
    vm.boiler.temperatureStable = true;
    vm.ui.brewVolumetric = true;
    vm.ui.hasPrevProfile = true;
    vm.ui.hasNextProfile = true;
    setProfile(vm.selected, "Classic espresso", 93.0f, 36.0f, 30.0f);
    vm.preview = vm.selected;
    vm.steamTarget = 135.0f;
    vm.waterTarget = 90.0f;
    vm.grind.targetWeight = 18.0f;
    vm.grind.targetTimeMs = 12500;
    vm.local.awake = true;
    return vm;
}

void lastShot(ViewModel &vm) {
    vm.local.lastValid = true;
    vm.local.lastTimeS = 27.4f;
    vm.local.lastWeight = 36.2f;
    vm.local.lastZone = 1;
}

void shot(ViewModel &vm, float seconds, float weight, const char *phase, bool active) {
    BrewVM &b = vm.brew;
    b.valid = true;
    b.active = active;
    b.complete = !active;
    copyText(b.phaseName, phase);
    b.phaseIndex = 2;
    b.phaseCount = 3;
    b.elapsedMs = static_cast<uint32_t>(seconds * 1000);
    b.volumetric = true;
    b.currentWeight = weight;
    b.targetWeight = 36.0f;
    b.targetTimeS = 30.0f;
    b.progress = weight / 36.0f;
    b.dose = 18.0f;
    b.temperature = 93.0f;
    vm.boiler.currentTemp = 93.0f - 7 * (1 - expf(-weight / 22));
    vm.boiler.currentPressure = active ? 8.9f : 0;
    vm.ui.active = active;
    vm.scale.weight = weight;
    vm.local.doneAgeMs = active ? 100000 : 5000;
}

// Synthetic shot for the chart page: 3 bar soak for 8 s, then 9 bar.
void fillShot(ShotRecorder &shots, float seconds, float weightEnd) {
    shots.reset(30.0f, 36.0f);
    const int n = static_cast<int>(seconds * 1000 / ShotRecorder::INTERVAL_MS);
    for (int i = 0; i < n; i++) {
        const float t = i * ShotRecorder::INTERVAL_MS / 1000.0f;
        const float target = t < 8.0f ? 3.0f : 9.0f;
        const float start = t < 8.0f ? 0.0f : 8.0f;
        const float pressure = target * (1.0f - expf(-(t - start) / 1.2f)) + (t < 8.0f ? 0.0f : 3.0f * expf(-(t - 8.0f) / 1.2f));
        const float flow = t < 6.5f ? 0.0f : 1.8f + 0.2f * sinf(t);
        const float weight = t < 6.5f ? 0.0f : weightEnd * (t - 6.5f) / (seconds - 6.5f);
        shots.add(pressure, flow, weight, i == 32);
    }
}

struct State {
    const char *name;
    const char *description;
};

const State STATES[] = {
    {"standby", "The always-on clock (machine off)"},
    {"standby-awake", "A touch: the woken clock with the glass power disc"},
    {"home-heating", "Menu right after power on, heating to 93"},
    {"home", "Menu, ready"},
    {"standby-hold", "Menu, held for 1.35 s: the turn-off ring at 62 %"},
    {"brew-hold", "Ready, held for 0.8 s: the turn-off ring at 30 %, the arcs gone"},
    {"home-steam", "Menu in Steam mode, heating"},
    {"home-steam-ready", "Menu in Steam mode, ready"},
    {"home-cooling", "Menu back in Brew mode after steam, 128 above the tick"},
    {"home-update", "Menu with an update waiting"},
    {"home-grinder", "Menu with a grinder"},
    {"heating", "Brew screen heating, 62 of 93"},
    {"heating-late", "Brew screen heating, 84 of 93"},
    {"heating-hint", "Brew screen heating after a tap on the disc"},
    {"ready", "Ready"},
    {"between", "Ready with the last shot on top"},
    {"resting", "Resting after 5 min"},
    {"cooling", "Cooling after steam, 124"},
    {"after-shot", "After a shot, the boiler climbing back from 85.5"},
    {"ready-noscale", "Ready without a scale"},
    {"ready-search", "Ready, looking for the scale"},
    {"ready-flush", "Ready, a flush is due: the disc is Flush"},
    {"ready-wifi-off", "Ready, Wi-Fi off"},
    {"ready-wifi-search", "Ready, Wi-Fi reconnecting"},
    {"ready-water", "Ready with the water low warning"},
    {"ready-long", "Ready with a long profile name"},
    {"ready-weighing", "Ready with 18.4 g on the scale"},
    {"brew-saved", "Ready after Adjust saved"},
    {"brew-confirm", "The brew-anyway question"},
    {"adjust", "Adjust, yield"},
    {"adjust-temp", "Adjust, temperature"},
    {"profiles", "Profile picker"},
    {"brewing-pre", "Brewing, preinfusion at 4 s"},
    {"brewing", "Brewing at 17 s"},
    {"brewing-window", "Brewing in the window at 27 s"},
    {"brewing-noscale", "Brewing without a scale at 20 s"},
    {"chart", "Brewing, the chart page at 20 s"},
    {"done-recovering", "Done while the boiler recovers"},
    {"done", "Done, ready again"},
    {"done-grind", "Done, fast, with the grind advice in dots"},
    {"flush", "Flush"},
    {"steam", "Steam heating, 108 of 135"},
    {"steam-123", "Steam heating to a 123 target"},
    {"steam-ready", "Steam ready"},
    {"water-heating", "Hot water heating, 64 of 90"},
    {"water", "Hot water ready"},
    {"water-pouring", "Hot water: the pump runs, the knob still closed"},
    {"water-flowing", "Hot water flowing, the boiler sags"},
    {"grind", "Grind by weight"},
    {"grinding", "Grinding, 11.4 g"},
    {"info", "Info"},
    {"info-ap", "Info in setup mode"},
    {"settings", "Settings: screen rotation"},
    {"error-popup", "The error popup: machine not connected"},
    {"settings-brightness", "Settings: brightness"},
    {"settings-autooff", "Settings: turn off after"},
    {"settings-qr", "Settings: the web app's QR code"},
    {"welcome", "First run"},
    {"error-hot", "Too hot, 152"},
    {"error-hot-ok", "Cool enough, 96"},
    {"error-link", "Connecting to the controller"},
    {"error-link-long", "The controller link after 60 s"},
    {"error-mismatch", "Version mismatch"},
    {"error-sensor", "Temperature sensor"},
    {"update", "Software update 40 %"},
    {"autotune", "Tuning the heater"},
};

} // namespace

void list() {
    for (const State &s : STATES)
        printf("%-18s %s\n", s.name, s.description);
}

bool apply(AnitaUI *ui, const char *state) {
    ViewModel vm = base();
    ScreenId screen = ScreenId::Brew;
    const std::string n = state;
    auto msg = [&vm](const char *t) { copyText(vm.local.message, t); };
    if (n == "standby" || n == "standby-awake") {
        screen = ScreenId::Standby;
        vm.system.mode = MODE_STANDBY;
        vm.boiler.currentTemp = 31;
        vm.local.awake = n == "standby-awake";
    } else if (n == "home-heating") {
        screen = ScreenId::Menu;
        vm.boiler.currentTemp = 58;
    } else if (n == "home") {
        screen = ScreenId::Menu;
    } else if (n == "standby-hold") {
        screen = ScreenId::Menu;
        vm.local.holdK = 0.62f;
    } else if (n == "brew-hold") {
        vm.local.holdK = 0.3f;
    } else if (n == "home-steam" || n == "home-steam-ready") {
        screen = ScreenId::Menu;
        vm.system.mode = MODE_STEAM;
        vm.boiler.targetTemp = 135;
        vm.boiler.currentTemp = n == "home-steam" ? 112 : 135;
    } else if (n == "home-cooling") {
        screen = ScreenId::Menu;
        vm.boiler.currentTemp = 128;
    } else if (n == "home-update") {
        screen = ScreenId::Menu;
        vm.system.updateAvailable = true;
    } else if (n == "home-grinder") {
        screen = ScreenId::Menu;
        vm.system.grindAvailable = true;
    } else if (n == "heating") {
        vm.boiler.currentTemp = 62;
    } else if (n == "heating-late") {
        vm.boiler.currentTemp = 84;
    } else if (n == "heating-hint") {
        vm.boiler.currentTemp = 80;
        msg("Ready at 93\xC2\xB0");
    } else if (n == "ready") {
    } else if (n == "between") {
        lastShot(vm);
    } else if (n == "resting") {
        lastShot(vm);
        vm.local.resting = true;
    } else if (n == "cooling") {
        vm.boiler.currentTemp = 124;
    } else if (n == "after-shot") {
        vm.boiler.currentTemp = 87;
        vm.local.dipFrom = 85.5f;
        lastShot(vm);
    } else if (n == "ready-noscale") {
        vm.system.volumetricAvailable = false;
        vm.system.scaleAvailable = false;
        vm.system.scaleConnected = false;
    } else if (n == "ready-search") {
        vm.system.volumetricAvailable = false;
        vm.local.scaleSearching = true;
        vm.system.scaleConnected = false;
    } else if (n == "ready-flush") {
        vm.warnings.warn[static_cast<int>(Warning::Flush)] = true; // round 13: the disc is Flush until one ran
    } else if (n == "ready-wifi-off") {
        vm.system.wifi = false;
    } else if (n == "ready-wifi-search") {
        vm.system.wifi = false;
        vm.local.wifiSearching = true;
    } else if (n == "ready-water") {
        vm.warnings.warn[static_cast<int>(Warning::Water)] = true;
    } else if (n == "ready-long") {
        setProfile(vm.selected, "Blooming espresso with a long name", 92, 40, 38);
        vm.boiler.targetTemp = 92;
        vm.boiler.currentTemp = 92;
    } else if (n == "ready-weighing") {
        vm.scale.weight = 18.4f;
    } else if (n == "brew-saved") {
        msg("Saved");
    } else if (n == "brew-confirm") {
        vm.ui.brewConfirmVisible = true;
        vm.warnings.error[static_cast<int>(Warning::Water)] = true;
    } else if (n == "adjust" || n == "adjust-temp") {
        vm.ui.brewAdjust = true;
        vm.local.adjustField = n == "adjust" ? 2 : 0;
    } else if (n == "profiles") {
        screen = ScreenId::Profiles;
    } else if (n == "brewing-pre") {
        screen = ScreenId::Status;
        shot(vm, 4, 0, "Preinfusion", true);
    } else if (n == "brewing") {
        screen = ScreenId::Status;
        shot(vm, 17, 13.6f, "Extraction", true);
    } else if (n == "brewing-window") {
        screen = ScreenId::Status;
        shot(vm, 27, 31.2f, "Extraction", true);
    } else if (n == "brewing-noscale") {
        screen = ScreenId::Status;
        shot(vm, 20, 19, "Extraction", true);
        vm.brew.volumetric = false;
        vm.system.volumetricAvailable = false;
    } else if (n == "chart") {
        screen = ScreenId::Status;
        shot(vm, 20, 17.5f, "Extraction", true);
        vm.local.chart = true;
        fillShot(ui->shotRecorder(), 20, 17.5f);
    } else if (n == "done-recovering") {
        screen = ScreenId::Status;
        shot(vm, 29.3f, 36.2f, "Finished", false);
        vm.boiler.currentTemp = 88.5f;
    } else if (n == "done") {
        screen = ScreenId::Status;
        shot(vm, 29.3f, 36.2f, "Finished", false);
        vm.local.lastDripS = 25.0f; // first drops at 4.3 s: Good, keep the grind
        vm.boiler.currentTemp = 93;
    } else if (n == "done-grind") {
        screen = ScreenId::Status;
        shot(vm, 21.0f, 36.1f, "Finished", false); // fast: 15.5 s from the first drops, "Finer: 3-4 dots"
        vm.local.lastDripS = 15.5f;
        vm.boiler.currentTemp = 93;
    } else if (n == "flush") {
        screen = ScreenId::Status;
        shot(vm, 1.6f, 0, "Flush", true);
        vm.brew.isUtility = true;
        vm.brew.targetTimeS = 5;
        vm.boiler.currentTemp = 93;
    } else if (n == "steam" || n == "steam-123" || n == "steam-ready") {
        screen = ScreenId::Steam;
        vm.system.mode = MODE_STEAM;
        vm.boiler.targetTemp = n == "steam-123" ? 123 : 135;
        vm.boiler.currentTemp = n == "steam" ? 108 : n == "steam-123" ? 101 : 135;
    } else if (n == "water-heating" || n == "water" || n == "water-pouring" || n == "water-flowing") {
        screen = ScreenId::Water;
        vm.system.mode = MODE_WATER;
        vm.boiler.targetTemp = 90;
        vm.boiler.currentTemp = n == "water-heating" ? 64 : 90;
        vm.ui.active = n == "water-pouring" || n == "water-flowing";
        if (n == "water-flowing") {
            vm.boiler.currentFlow = 6; // the screen counts the millilitres from this as frames pass
            vm.boiler.currentTemp = 87;
        }
    } else if (n == "grind" || n == "grinding") {
        screen = ScreenId::Grind;
        vm.system.mode = MODE_GRIND;
        vm.system.grindAvailable = true;
        vm.ui.grindVolumetric = true;
        vm.ui.grindActive = n == "grinding";
        vm.scale.weight = 11.4f;
    } else if (n == "info") {
        screen = ScreenId::Info;
    } else if (n == "error-popup") {
        screen = ScreenId::Standby;
        vm.local.awake = true;
    } else if (n == "settings" || n == "settings-brightness" || n == "settings-autooff" || n == "settings-qr") {
        screen = ScreenId::Settings;
        setSettingsFirstPage(n == "settings-brightness" ? 1 : n == "settings-autooff" ? 4 : n == "settings-qr" ? 5 : 0);
        vm.system.brightness = 12;
        vm.system.standbyTimeoutMs = 30 * 60000;
    } else if (n == "info-ap") {
        screen = ScreenId::Info;
        vm.system.wifi = false;
        vm.system.apActive = true;
        copyText(vm.system.qrContent, "WIFI:S:AnitaMate-Setup;;;;");
    } else if (n == "welcome") {
        screen = ScreenId::Welcome;
        vm.system.mode = MODE_STANDBY;
        vm.system.setupDone = false;
        vm.system.apActive = true;
        vm.system.wifi = false;
        copyText(vm.system.qrContent, "WIFI:S:AnitaMate-Setup;;;;");
    } else if (n == "error-hot" || n == "error-hot-ok") {
        screen = ScreenId::Error;
        vm.system.state = SystemState::Error;
        vm.system.errorCode = 4;
        vm.system.mode = MODE_STANDBY;
        vm.boiler.currentTemp = n == "error-hot" ? 152 : 96;
        vm.boiler.tempSensorFault = true;
    } else if (n == "error-sensor") {
        screen = ScreenId::Error;
        vm.system.state = SystemState::Error;
        vm.system.errorCode = 4;
        vm.system.mode = MODE_STANDBY;
        vm.boiler.currentTemp = 0;
        vm.boiler.tempSensorFault = true;
    } else if (n == "error-link") {
        screen = ScreenId::Error;
        vm.system.state = SystemState::WaitingController;
        vm.system.controllerConnected = false;
    } else if (n == "error-link-long") {
        screen = ScreenId::Error;
        vm.system.state = SystemState::Error;
        vm.system.errorCode = 5; // ERROR_CODE_TIMEOUT
        vm.system.controllerConnected = false;
    } else if (n == "error-mismatch") {
        screen = ScreenId::Error;
        vm.system.state = SystemState::ProtocolMismatch;
    } else if (n == "update") {
        screen = ScreenId::Standby;
        vm.system.state = SystemState::Updating;
        vm.system.otaProgress = 40;
        vm.system.mode = MODE_STANDBY;
    } else if (n == "autotune") {
        screen = ScreenId::Standby;
        vm.system.state = SystemState::Autotuning;
        vm.system.mode = MODE_STANDBY;
    } else {
        return false;
    }
    if (screen == ScreenId::Profiles)
        vm.preview = vm.selected;
    // a finished shot with a scale ended on its weight (the grind advice only follows those)
    if (screen == ScreenId::Status && vm.brew.valid && !vm.brew.active && vm.brew.volumetric)
        vm.brew.endedOnWeight = true;
    // round 13: every shot state draws its live pressure (the graph reads the recorder)
    if (screen == ScreenId::Status && vm.brew.valid && !vm.brew.isUtility && n != "chart")
        fillShot(ui->shotRecorder(), vm.brew.elapsedMs / 1000.0f, vm.brew.currentWeight);
    ui->setPreview(screen, vm);
    if (n == "error-popup")
        ui->showError("Machine not connected",
                      "The screen can't reach the controller. Check the cable and that the machine is switched on.");
    return true;
}

} // namespace anita_preview
#endif
