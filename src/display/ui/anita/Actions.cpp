#include "Actions.h"

#include "AnitaUI.h"
#include <Arduino.h>
#include <WiFi.h>
#include <display/core/EventLog.h>
#include <display/main.h>
#include <display/plugins/BLEScalePlugin.h>
#include <display/plugins/SmartDosePlugin.h>

namespace anita::actions {

using anita::ScreenId;

namespace {
AnitaUI *ui() { return controller.getUI(); }
bool machineReady() {
    return controller.getClientController()->isConnected() && !controller.getSystemInfo().protocolMismatch && controller.isReady();
}
bool machineOffScreen() {
    const ScreenId s = ui()->getCurrentScreen();
    return s == ScreenId::Standby || s == ScreenId::Welcome || s == ScreenId::Error;
}
} // namespace

// ---- Power and navigation ----

void powerOn() {
    if (!controller.getClientController()->isConnected()) {
        ui()->showError("Machine not connected",
                        "The screen can't reach the controller. Check the cable and that the machine is switched on.");
        return;
    }
    if (!machineReady()) {
        ui()->showError("Machine not ready", "The controller is still starting. Try again in a moment.");
        return;
    }
    ui()->onPowerOn();
    controller.deactivateStandby(); // MODE_BREW: the mode event opens the menu (AnitaUI::onPowerOn)
}

void powerOff() {
    controller.activateStandby(); // MODE_STANDBY: heater off, the mode event opens the always-on clock
    ui()->onPowerOff();
}

void wake() { ui()->wake(); }

void menu() {
    // Leaving a mode screen stops a pour or a grind (never a shot); the machine stays in its mode.
    if (controller.isActive() && !controller.isBrewActive())
        controller.deactivate();
    if (controller.isGrindActive())
        controller.deactivateGrind();
    ui()->changeScreen(ScreenId::Menu);
}

void modeBrew() {
    if (controller.isActive() && !controller.isBrewActive())
        controller.deactivate();
    controller.setMode(MODE_BREW); // the mode event opens the brew screen
    ui()->changeScreen(ScreenId::Brew);
}

void modeSteam() {
    if (controller.isActive() && !controller.isBrewActive())
        controller.deactivate();
    if (!controller.getSystemInfo().capabilities.dualBoiler)
        controller.setMode(MODE_STEAM);
    ui()->changeScreen(ScreenId::Steam);
}

void modeWater() {
    if (controller.isActive() && !controller.isBrewActive())
        controller.deactivate();
    controller.setMode(MODE_WATER);
    ui()->changeScreen(ScreenId::Water);
}

void openModeScreen() {
    switch (controller.getMode()) {
    case MODE_STEAM:
        ui()->changeScreen(ScreenId::Steam);
        break;
    case MODE_WATER:
        ui()->changeScreen(ScreenId::Water);
        break;
    case MODE_GRIND:
        ui()->changeScreen(ScreenId::Grind);
        break;
    default:
        ui()->changeScreen(ScreenId::Brew);
        break;
    }
}

void grindScreen() {
    controller.setMode(MODE_GRIND);
    controller.deactivate();
    ui()->changeScreen(ScreenId::Grind);
}

void infoScreen() { ui()->openInfo(); }

void infoBack() { ui()->closeInfo(); }

void settingsScreen() { ui()->changeScreen(ScreenId::Settings); }

void settingsBack() { ui()->changeScreen(controller.getMode() == MODE_STANDBY ? ScreenId::Standby : ScreenId::Menu); }

// The steps of "Turn off after" (ms, 0 never); a value set elsewhere snaps to the nearest step.
constexpr int AUTO_OFF_STEPS[] = {0, 15 * 60000, 30 * 60000, 60 * 60000, 120 * 60000};
constexpr int AUTO_OFF_N = sizeof(AUTO_OFF_STEPS) / sizeof(AUTO_OFF_STEPS[0]);

int autoOffStep(int ms) {
    int best = 0;
    for (int i = 1; i < AUTO_OFF_N; i++)
        if (abs(AUTO_OFF_STEPS[i] - ms) < abs(AUTO_OFF_STEPS[best] - ms))
            best = i;
    return best;
}

void settingChange(Setting s, int dir) {
    Settings &settings = controller.getSettings();
    switch (s) {
    case Setting::Rotation:
        settings.setDisplayRotated(!settings.isDisplayRotated());
        break;
    case Setting::Brightness:
        settings.setMainBrightness(constrain(settings.getMainBrightness() + dir, 1, 16));
        break;
    case Setting::AlwaysOn:
        settings.setStandbyBrightness(settings.getStandbyBrightness() > 0 ? 0 : 8);
        break;
    case Setting::Clock:
        settings.setClockFormat(!settings.isClock24hFormat());
        break;
    case Setting::AutoOff:
        settings.setStandbyTimeout(AUTO_OFF_STEPS[constrain(autoOffStep(settings.getStandbyTimeout()) + dir, 0, AUTO_OFF_N - 1)]);
        break;
    default: // WebApp (the QR only) or Count (a page turn): nothing to change
        break;
    }
    ui()->settingsEdited();
}

void profilesScreen() { ui()->onProfileSwitch(); }

void profilesBack() { ui()->changeScreen(ScreenId::Brew); }

void welcomeContinue() { ui()->onWelcomeContinue(); }

// ---- Status row ----

void wifiTap() {
    const ViewModel &vm = ui()->viewModel();
    if (!vm.system.wifi && !vm.system.apActive) {
        WiFi.reconnect();
        ui()->onWifiSearch();
        return;
    }
    if (!machineOffScreen())
        infoScreen();
}

void scaleTap() {
    const ViewModel &vm = ui()->viewModel();
    if (!vm.system.scaleConnected) {
        BLEScales.scan();
        ui()->onScaleSearch();
        return;
    }
    const int battery = vm.local.scaleBattery;
    char buf[32];
    if (battery >= 0 && battery <= 100)
        snprintf(buf, sizeof buf, "Scale %d%%", battery);
    else
        snprintf(buf, sizeof buf, "Scale connected");
    ui()->showMessage(buf, 2200);
}

void updateTap() {
    if (!machineOffScreen())
        infoScreen();
}

void nextWarning() { ui()->showNextWarning(); }

// ---- Brew ----

void brewStart() {
    // Start works at any temperature and asks nothing: Flush sits beside it, the owner chooses (no "Brew anyway?")
    const ViewModel &vm = ui()->viewModel();
    if (!heaterOn(vm))
        return;
    eventLog.info("ui: Start tapped at %.1f\xC2\xB0 (target %.0f\xC2\xB0)", static_cast<double>(vm.boiler.currentTemp),
                  static_cast<double>(setTarget(vm)));
    controller.activate(true);
}

void hint() {
    char buf[32];
    snprintf(buf, sizeof buf, "Ready at %d\xC2\xB0", static_cast<int>(lroundf(controller.getTargetTemp())));
    ui()->showMessage(buf, 2200);
}

void brewStop() {
    eventLog.info("ui: Stop tapped, %s", controller.isActive() ? "a process runs" : "nothing runs");
    controller.deactivate();
    if (controller.isActive())
        controller.onFlushRelease();
    if (controller.isActive())
        eventLog.error("ui: still running after Stop"); // rare and the one that matters: on flash at once
}

void finishShot() {
    controller.deactivate();
    controller.clear();
}


void doneAgain() {
    if (!heaterOn(ui()->viewModel()))
        return;
    eventLog.info("ui: Start tapped on Done");
    controller.activate(true); // clears the last shot first
    if (controller.isActive())
        ui()->restartShot();
}

void doneMenu() {
    finishShot();
    menu();
}

void flushFromMenu() {
    ui()->setFlushReturn(ScreenId::Menu);
    controller.onFlush();
}

void flushToCool() {
    ui()->setFlushReturn(ScreenId::Brew);
    controller.onFlush();
}

void tare() {
    SmartDose.onTare(true);
    SmartDose.onTare(false);
    controller.getClientController()->tare();
    controller.getClientController()->tareHardwareScale();
    BLEScales.tare();
    ui()->onTare();
}

void setDose() {
    SmartDose.setDose();
    ui()->markDirty();
}

void previousProfile() { ui()->onPreviousProfile(); }

void nextProfile() { ui()->onNextProfile(); }

void adjust() {
    ui()->setAdjustField(2); // the target (yield, or time without a scale)
    ui()->changeBrewScreenMode(BrewMode::Adjust);
}

void adjustSave() {
    controller.onProfileSave();
    ui()->markProfileClean();
    ui()->changeBrewScreenMode(BrewMode::Ready);
    ui()->showMessage("Saved", 2500);
}

void adjustBack() {
    const bool dirty = ui()->viewModel().selected.dirty;
    ui()->changeBrewScreenMode(BrewMode::Ready);
    if (!dirty)
        return;
    // Drop the changes: load the saved profile again.
    ProfileManager *pm = controller.getProfileManager();
    const String id = pm->getSelectedProfile().id;
    pm->selectProfile(id);
    ui()->markProfileClean();
    ui()->showMessage("Not saved", 2500);
}

void adjustField(int field) { ui()->setAdjustField(field); }

namespace {
void adjustStep(int dir) {
    const int field = ui()->adjustField();
    ui()->markProfileDirty();
    switch (field) {
    case 0:
        dir > 0 ? controller.raiseTemp() : controller.lowerTemp();
        break;
    case 1: {
        Profile &p = controller.getProfileManager()->getSelectedProfile();
        p.dose = constrain(p.dose + dir * 0.5f, 5.0f, 30.0f);
        break;
    }
    case 3: // Time beside Yield: the phases' durations
        controller.getProfileManager()->getSelectedProfile().adjustDuration(dir);
        break;
    default:
        dir > 0 ? controller.raiseBrewTarget() : controller.lowerBrewTarget();
        break;
    }
    ui()->markDirty();
}
} // namespace

void adjustLower() { adjustStep(-1); }

void adjustRaise() { adjustStep(1); }

void warningBack() { controller.cancelBrewConfirm(); }

void warningIgnore() {
    eventLog.info("ui: Start anyway tapped");
    ui()->setBrewConfirmVisible(false);
    controller.activate(true);
}

// ---- Steam / water / grind ----

void steamTempLower() {
    if (!controller.getSystemInfo().capabilities.dualBoiler)
        controller.lowerTemp();
    else
        controller.lowerSteamTemp();
}

void steamTempRaise() {
    if (!controller.getSystemInfo().capabilities.dualBoiler)
        controller.raiseTemp();
    else
        controller.raiseSteamTemp();
}

void steamStop() {
    eventLog.info("ui: steam Stop tapped");
    if (controller.isActive())
        controller.deactivate();
    controller.setMode(MODE_BREW); // the target drops to the shot temperature; Flush on Brew cools it faster
    ui()->changeScreen(ScreenId::Menu);
}

void simpleProcessToggle() {
    const ScreenId screen = ui()->getCurrentScreen();
    if (controller.getSystemInfo().capabilities.dualBoiler && screen == ScreenId::Steam) {
        controller.toggleSteamHeater();
        ui()->markDirty();
        return;
    }
    if (controller.getSystemInfo().capabilities.dualBoiler && screen == ScreenId::Water) {
        controller.toggleWaterValve();
        ui()->markDirty();
        return;
    }
    if (controller.getMode() != MODE_STEAM) {
        controller.isActive() ? controller.deactivate() : controller.activate();
        ui()->markDirty();
    }
}

// Reads the live setting rather than the last render's copy, so a change made from the web in between is not undone.
void grindMode(bool byWeight) {
    const bool current = controller.isVolumetricAvailable() && controller.getSettings().isVolumetricTarget();
    if (byWeight != current) {
        controller.onTargetToggle();
        ui()->markDirty();
    }
}

void grindTargetLower() { controller.lowerGrindTarget(); }

void grindTargetRaise() { controller.raiseGrindTarget(); }

void grindToggle() {
    controller.isGrindActive() ? controller.deactivateGrind() : controller.activateGrind();
    ui()->markDirty();
}

// ---- Profile picker ----

void profileLoad() { ui()->onProfileSelect(); }

void pickerPrevious() { ui()->onPickerStep(-1); }

void pickerNext() { ui()->onPickerStep(1); }

// ---- Problems ----

void restart() { ESP.restart(); }

} // namespace anita::actions
