// Hand-made ViewModels for every screen state of the Anita UI, so `--screen <state> --screenshot out.bmp`
// renders the same picture on every run (no clock, network or mock-controller timing involved).
#ifndef ANITA_LEGACY_UI
#include "AnitaPreview.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <display/ui/anita/AnitaUI.h>

using namespace anita;

namespace anita_preview {

namespace {

void setProfile(ProfileVM &p, const char *name, const char *description, float temp, float weight, float time) {
    p.valid = true;
    copyText(p.id, name);
    copyText(p.name, name);
    copyText(p.description, description);
    p.temperature = temp;
    p.targetWeight = weight;
    p.volumetric = weight > 0;
    p.durationS = time;
    p.dose = 18.0f;
    p.mainPressure = 9.0f;
    p.phaseCount = 2;
    // The mockups' "Classic" curve (docs/design/final/html/build.py CLASSIC): short soak, ramp, easing 9 to 8 bar.
    const float t[] = {0, 0.07f * time, 0.24f * time, 0.33f * time, time};
    const float bar[] = {0, 2.5f, 2.5f, 9, 8};
    p.curvePoints = 5;
    for (int i = 0; i < 5; i++) {
        p.curveT[i] = t[i];
        p.curveP[i] = bar[i];
    }
}

// A ready machine on the Brew screen with a scale: the base of every state.
ViewModel base() {
    ViewModel vm;
    SystemVM &s = vm.system;
    s.state = SystemState::Ready;
    s.mode = 1; // MODE_BREW
    s.controllerConnected = true;
    s.wifi = true;
    s.pressureAvailable = true;
    s.volumetricAvailable = true;
    s.scaleAvailable = true;
    s.grindAvailable = false;
    s.clock24h = true;
    copyText(s.time, "7:42");
    copyText(s.ip, "192.168.1.42");
    copyText(s.network, "Home Wi-Fi");
    copyText(s.hostname, "anitamate.local");
    copyText(s.qrContent, "http://192.168.1.42/");
    copyText(s.displayVersion, "1.6.2");
    copyText(s.controllerVersion, "1.6.2");

    vm.boiler.currentTemp = 93.0f;
    vm.boiler.targetTemp = 93.0f;
    vm.boiler.temperatureStable = true;
    vm.boiler.heatEtaS = 0;

    vm.ui.brewVolumetric = true;
    vm.ui.hasPrevProfile = true;
    vm.ui.hasNextProfile = true;

    setProfile(vm.selected, "Classic 9 bar", "Short soak, then a steady 9 bar", 93.0f, 36.0f, 30.0f);
    vm.preview = vm.selected;
    copyText(vm.previousName, "Turbo shot");
    copyText(vm.nextName, "Blooming espresso");
    vm.steamTarget = 135.0f;
    vm.waterTarget = 90.0f;
    vm.grind.targetWeight = 18.0f;
    vm.grind.targetTimeMs = 12000;
    return vm;
}

void brewing(ViewModel &vm, float seconds, float weight, bool complete) {
    BrewVM &b = vm.brew;
    b.valid = true;
    b.active = !complete;
    b.complete = complete;
    copyText(b.phaseName, complete ? "Finished" : "Extraction");
    b.phaseIsBrew = true;
    b.phaseIndex = 1;
    b.phaseCount = 2;
    b.phaseTargetPressure = 9.0f;
    b.phaseStartFraction = 8.0f / 30.0f;
    b.elapsedMs = static_cast<uint32_t>(seconds * 1000);
    b.volumetric = true;
    b.currentWeight = weight;
    b.targetWeight = 40.0f;
    b.targetTimeS = 30.0f;
    b.progress = weight / 40.0f;
    b.dose = 18.0f;
    b.temperature = 93.0f;
    b.shotMaxPressure = 9.1f;
    b.shotAvgFlow = 1.6f;
    vm.boiler.currentPressure = complete ? 0.0f : 8.9f;
    vm.boiler.targetPressure = complete ? 0.0f : 9.0f;
    vm.boiler.currentFlow = complete ? 0.0f : 2.1f;
    vm.boiler.currentTemp = 92.6f;
    vm.ui.active = !complete;
    vm.scale.weight = weight;
}

// Synthetic 24 s shot for the chart mode: 3 bar pre-infusion for 8 s, then 9 bar.
void fillShot(ShotRecorder &shots, float seconds) {
    shots.reset(30.0f, 40.0f);
    const int n = static_cast<int>(seconds * 1000 / ShotRecorder::INTERVAL_MS);
    for (int i = 0; i < n; i++) {
        const float t = i * ShotRecorder::INTERVAL_MS / 1000.0f;
        const float target = t < 8.0f ? 3.0f : 9.0f;
        const float start = t < 8.0f ? 0.0f : 8.0f;
        const float pressure = target * (1.0f - expf(-(t - start) / 1.2f)) + (t < 8.0f ? 0.0f : 3.0f * expf(-(t - 8.0f) / 1.2f));
        const float flow = t < 3.0f ? 3.5f - t * 0.6f : t < 8.0f ? 1.2f : 2.0f + 0.2f * sinf(t);
        const float weight = t < 6.0f ? 0.0f : 31.2f * (t - 6.0f) / (seconds - 6.0f);
        shots.add(pressure, flow, weight, i == 32);
    }
}

// A 300 x 300 stand-in for an SD-card profile picture (the real ones come from ProfileManager): a crema disc
// in a cup, so the picker's downscale and round edge can be checked in a screenshot.
const lv_img_dsc_t *demoProfileImage() {
    static lv_color_t pixels[300 * 300];
    static lv_img_dsc_t dsc;
    static bool made = false;
    if (!made) {
        made = true;
        const lv_color_t cup = lv_color_hex(0xF7E7D6);
        const lv_color_t crema = lv_color_hex(0xAD7942);
        const lv_color_t dark = lv_color_hex(0x5A493A);
        for (int y = 0; y < 300; y++) {
            for (int x = 0; x < 300; x++) {
                const float dx = x - 150.0f;
                const float dy = y - 150.0f;
                const float r = sqrtf(dx * dx + dy * dy);
                lv_color_t c = cup;
                if (r < 110.0f) {
                    const float swirl = 0.5f + 0.5f * sinf(r / 9.0f + atan2f(dy, dx) * 2.0f);
                    c = lv_color_mix(crema, dark, static_cast<lv_opa_t>(255 - swirl * 90.0f - r));
                }
                pixels[y * 300 + x] = c;
            }
        }
        dsc.header.always_zero = 0;
        dsc.header.cf = LV_IMG_CF_TRUE_COLOR;
        dsc.header.w = 300;
        dsc.header.h = 300;
        dsc.data_size = sizeof(pixels);
        dsc.data = reinterpret_cast<const uint8_t *>(pixels);
    }
    return &dsc;
}

struct State {
    const char *name;
    const char *description;
};

const State STATES[] = {
    {"standby", "Standby, clock and Ready"},
    {"standby-warming", "Standby while heating, 78 of 93 degC"},
    {"menu", "Menu, Brew current"},
    {"brew", "Brew ready, Classic 9 bar"},
    {"brew-adjust", "Brew in adjust mode, dirty"},
    {"brew-confirm", "Brew with the confirm overlay (water low, scale lost)"},
    {"brewing", "Status at 24 s / 31.2 g"},
    {"brew-done", "Status, shot complete 40.2 g in 31 s"},
    {"brew-chart", "Status in chart mode at 24 s"},
    {"steam", "Steam heating, 128 of 135 degC (dual boiler, so the toggle shows)"},
    {"water", "Hot water, ready"},
    {"grind", "Grind by weight, 18.0 g"},
    {"info", "Info with QR code"},
    {"profiles", "Profile picker"},
    {"welcome", "First-run welcome"},
    {"error", "Fault T1: temperature runaway"},
    {"updating", "Updating the display, 64 %"},
    {"waiting", "Waiting for the controller"},
    {"profiles-image", "Profile picker showing the SD-card picture"},
    {"profiles-last", "Profile picker on the last favourite, not in use, by time, long texts"},
    {"standby-notime", "Standby in MODE_STANDBY without a clock (heater off, no Wi-Fi)"},
    {"mismatch", "Version mismatch, the display is behind"},
    {"autotune", "Autotuning the heater"},
    {"welcome-waiting", "First-run welcome while waiting for the controller"},
    {"error-hot", "Fault T1 with the boiler at 172 degC"},
    {"menu-grind", "Menu with six rows (grind available)"},
    {"info-ap", "Info in access point mode"},
    {"info-offline", "Info without Wi-Fi, update available"},
    {"steam-active", "Steam on a single boiler, steaming at 134 degC"},
    {"steam-off", "Steam on a dual boiler with the steam heater off"},
    {"water-pouring", "Hot water while pouring"},
    {"grind-time", "Grind by time without a scale"},
    {"grind-active", "Grinding by weight, 12.4 g on the scale"},
    {"brewing-noscale", "Status at 24 s without a scale (time alone)"},
    {"brewing-heavy", "Status at 52 s / 104 g (weight drops its unit)"},
    {"brew-chart-done", "Status in chart mode, shot complete"},
    {"brew-dose", "Brew, Smart Dose waiting for the cup"},
    {"brew-dose-ready", "Brew, Smart Dose portafilter glyph, 18.3 g on the scale"},
    {"brew-noscale", "Brew without a scale (time hero, about 36 g)"},
    {"brew-time", "Brew with a time-only profile and a long name"},
    {"brew-warnings", "Brew with warnings in the status slot (tap it for the list)"},
    {"brew-adjust-time", "Brew adjust mode, stop by time, nothing to save"},
    {"brew-confirm-many", "Brew confirm overlay with every warning (and 4 more)"},
    {"steam-knob", "Steam heating on a single boiler (use the steam knob)"},
    {"brew-hint", "Brew on one of the first three visits (swipe up for the menu)"},
};

} // namespace

void list() {
    for (const State &s : STATES)
        printf("%-16s %s\n", s.name, s.description);
}

bool apply(AnitaUI *ui, const char *state) {
    ViewModel vm = base();
    ScreenId screen;
    const std::string name = state;
    if (name == "standby") {
        screen = ScreenId::Standby;
    } else if (name == "standby-warming") {
        screen = ScreenId::Standby;
        vm.boiler.currentTemp = 78.0f;
        vm.boiler.temperatureStable = false;
        vm.boiler.heatEtaS = 240;
    } else if (name == "menu") {
        screen = ScreenId::Menu;
    } else if (name == "brew") {
        screen = ScreenId::Brew;
    } else if (name == "brew-adjust") {
        screen = ScreenId::Brew;
        vm.ui.brewAdjust = true;
        vm.selected.dirty = true;
    } else if (name == "brew-confirm") {
        screen = ScreenId::Brew;
        vm.ui.brewConfirmVisible = true;
        vm.warnings.error[static_cast<int>(Warning::Water)] = true;
        vm.warnings.error[static_cast<int>(Warning::ScaleConnected)] = true;
    } else if (name == "brewing") {
        screen = ScreenId::Status;
        brewing(vm, 24.0f, 31.2f, false);
    } else if (name == "brew-done") {
        screen = ScreenId::Status;
        brewing(vm, 31.0f, 40.2f, true);
    } else if (name == "brew-chart") {
        screen = ScreenId::Status;
        brewing(vm, 24.0f, 21.6f, false);
        vm.ui.chartMode = true;
        fillShot(ui->shotRecorder(), 24.0f);
    } else if (name == "steam" || name == "steam-knob") {
        screen = ScreenId::Steam;
        vm.system.mode = 2;
        vm.system.dualBoiler = name == "steam"; // single boiler: the steam knob starts steam, no toggle
        vm.ui.steamActive = true;
        vm.boiler.currentTemp = 128.0f;
        vm.boiler.targetTemp = 135.0f;
        vm.boiler.temperatureStable = false;
    } else if (name == "water") {
        screen = ScreenId::Water;
        vm.system.mode = 3;
        vm.boiler.currentTemp = 90.0f;
        vm.boiler.targetTemp = 90.0f;
    } else if (name == "grind") {
        screen = ScreenId::Grind;
        vm.system.mode = 4;
        vm.system.grindAvailable = true;
        vm.ui.grindVolumetric = true;
    } else if (name == "info") {
        screen = ScreenId::Info;
    } else if (name == "profiles") {
        screen = ScreenId::Profiles;
    } else if (name == "welcome") {
        screen = ScreenId::Welcome;
        vm.system.setupDone = false;
        copyText(vm.system.qrContent, "WIFI:S:AnitaMate;;;;");
    } else if (name == "error") {
        screen = ScreenId::Error;
        vm.system.state = SystemState::Error;
        vm.system.errorCode = 4; // ERROR_CODE_RUNAWAY
        copyText(vm.system.errorLabel, "Temperature error, restart...");
        vm.boiler.tempSensorFault = true;
    } else if (name == "updating") {
        screen = ScreenId::Standby;
        vm.system.state = SystemState::Updating;
        vm.system.otaProgress = 64;
        copyText(vm.system.errorLabel, "Updating...");
    } else if (name == "waiting") {
        screen = ScreenId::Standby;
        vm.system.state = SystemState::WaitingController;
        vm.system.controllerConnected = false;
        copyText(vm.system.errorLabel, "Waiting for controller...");
    } else if (name == "standby-notime") {
        screen = ScreenId::Standby;
        vm.system.mode = 0; // MODE_STANDBY: no target temperature
        vm.system.wifi = false;
        vm.system.time[0] = '\0';
        vm.boiler.currentTemp = 61.0f;
        vm.boiler.targetTemp = 0.0f;
        vm.boiler.temperatureStable = false;
        vm.boiler.heatEtaS = -1;
    } else if (name == "mismatch") {
        screen = ScreenId::Standby;
        vm.system.state = SystemState::ProtocolMismatch;
        copyText(vm.system.errorLabel, "Version mismatch, update display");
    } else if (name == "autotune") {
        screen = ScreenId::Standby;
        vm.system.state = SystemState::Autotuning;
        vm.boiler.currentTemp = 104.0f;
        vm.boiler.temperatureStable = false;
        copyText(vm.system.errorLabel, "Autotuning...");
    } else if (name == "welcome-waiting") {
        screen = ScreenId::Welcome;
        vm.system.setupDone = false;
        vm.system.state = SystemState::WaitingController;
        vm.system.controllerConnected = false;
        copyText(vm.system.errorLabel, "Waiting for controller...");
        copyText(vm.system.qrContent, "WIFI:S:AnitaMate;;;;");
    } else if (name == "error-hot") {
        screen = ScreenId::Error;
        vm.system.state = SystemState::Error;
        vm.system.errorCode = 4; // ERROR_CODE_RUNAWAY
        copyText(vm.system.errorLabel, "Temperature error, restart...");
        vm.boiler.currentTemp = 172.0f;
        vm.boiler.tempSensorFault = true;
    } else if (name == "menu-grind") {
        screen = ScreenId::Menu;
        vm.system.grindAvailable = true;
        vm.warnings.warn[static_cast<int>(Warning::Water)] = true;
    } else if (name == "info-ap") {
        screen = ScreenId::Info;
        vm.system.wifi = false;
        vm.system.apActive = true;
        copyText(vm.system.ip, "4.4.4.1");
        copyText(vm.system.network, "AnitaMate");
        copyText(vm.system.qrContent, "WIFI:S:AnitaMate;;;;");
    } else if (name == "info-offline") {
        screen = ScreenId::Info;
        vm.system.wifi = false;
        vm.system.updateAvailable = true;
        copyText(vm.system.ip, "0.0.0.0");
        copyText(vm.system.network, "Disconnected");
        vm.system.qrContent[0] = '\0';
    } else if (name == "steam-active") {
        screen = ScreenId::Steam;
        vm.system.mode = 2;
        vm.boiler.currentTemp = 134.0f;
        vm.boiler.targetTemp = 135.0f;
        vm.ui.active = true;
    } else if (name == "steam-off") {
        screen = ScreenId::Steam;
        vm.system.dualBoiler = true;
        vm.ui.steamActive = false;
        vm.ui.active = false;
        vm.steamTarget = 0.0f;
        vm.boiler.currentTemp = 41.0f;
        vm.boiler.targetTemp = 0.0f;
    } else if (name == "water-pouring") {
        screen = ScreenId::Water;
        vm.system.mode = 3;
        vm.boiler.currentTemp = 89.0f;
        vm.boiler.targetTemp = 90.0f;
        vm.ui.active = true;
    } else if (name == "grind-time") {
        screen = ScreenId::Grind;
        vm.system.mode = 4;
        vm.system.grindAvailable = true;
        vm.system.volumetricAvailable = false;
        vm.system.scaleAvailable = false;
        vm.ui.grindVolumetric = false;
    } else if (name == "grind-active") {
        screen = ScreenId::Grind;
        vm.system.mode = 4;
        vm.system.grindAvailable = true;
        vm.ui.grindVolumetric = true;
        vm.ui.grindActive = true;
        vm.scale.weight = 12.4f;
    } else if (name == "brewing-noscale") {
        screen = ScreenId::Status;
        brewing(vm, 24.0f, 0.0f, false);
        vm.system.volumetricAvailable = false;
        vm.system.scaleAvailable = false;
        vm.ui.brewVolumetric = false;
        vm.brew.volumetric = false;
        vm.brew.progress = 24.0f / 30.0f;
    } else if (name == "brewing-heavy") {
        screen = ScreenId::Status;
        brewing(vm, 52.0f, 104.0f, false);
        vm.brew.targetWeight = 110.0f;
        vm.brew.progress = 104.0f / 110.0f;
    } else if (name == "brew-chart-done") {
        screen = ScreenId::Status;
        brewing(vm, 31.0f, 40.2f, true);
        vm.ui.chartMode = true;
        fillShot(ui->shotRecorder(), 31.0f);
    } else if (name == "profiles-image") {
        screen = ScreenId::Profiles;
        vm.preview.hasImage = true;
        vm.ui.profileDetailsVisible = true;
        vm.previewImage = demoProfileImage();
    } else if (name == "profiles-last") {
        screen = ScreenId::Profiles;
        setProfile(vm.preview, "Blooming espresso with a very long name", "", 92.5f, 0.0f, 42.0f);
        copyText(vm.preview.id, "blooming");
        copyText(vm.preview.description,
                 "A long bloom at low pressure, then a gentle rise to 6 bar and a slow decline to the end of the shot");
        copyText(vm.previousName, "Classic 9 bar");
        vm.nextName[0] = '\0';
        vm.ui.hasNextProfile = false;
    } else if (name == "brew-dose") {
        screen = ScreenId::Brew;
        vm.scale.doseState = 1; // cup claimed, no dose yet
        vm.scale.doseAvailable = false;
        vm.scale.doseWaiting = true;
    } else if (name == "brew-dose-ready") {
        screen = ScreenId::Brew;
        vm.scale.doseState = 3; // portafilter, dose ready
        vm.scale.doseAvailable = true;
        vm.scale.weight = 18.3f;
    } else if (name == "brew-noscale") {
        screen = ScreenId::Brew;
        vm.system.volumetricAvailable = false;
        vm.system.scaleAvailable = false;
        vm.ui.brewVolumetric = false;
    } else if (name == "brew-hint") {
        screen = ScreenId::Brew;
        vm.ui.swipeHint = true;
    } else if (name == "brew-time") {
        screen = ScreenId::Brew;
        setProfile(vm.selected, "Turbo shot with a long name that does not fit", "Fast and bright", 94.0f, 0.0f, 28.0f);
    } else if (name == "brew-warnings") {
        screen = ScreenId::Brew;
        vm.warnings.warn[static_cast<int>(Warning::Temperature)] = true;
        vm.warnings.warn[static_cast<int>(Warning::Flush)] = true;
        vm.warnings.error[static_cast<int>(Warning::Clean)] = true;
    } else if (name == "brew-adjust-time") {
        screen = ScreenId::Brew;
        vm.ui.brewAdjust = true;
        setProfile(vm.selected, "Turbo shot", "Fast and bright", 94.0f, 0.0f, 28.0f);
    } else if (name == "brew-confirm-many") {
        screen = ScreenId::Brew;
        vm.ui.brewConfirmVisible = true;
        for (int i = 0; i < static_cast<int>(Warning::Count); i++)
            vm.warnings.error[i] = true;
    } else {
        return false;
    }
    ui->setPreview(screen, vm);
    return true;
}

} // namespace anita_preview
#endif
