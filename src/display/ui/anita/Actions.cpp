#include "Actions.h"

#include "AnitaUI.h"
#include <Arduino.h>
#include <display/main.h>
#include <display/plugins/BLEScalePlugin.h>
#include <display/plugins/SmartDosePlugin.h>

namespace anita::actions {

using anita::ScreenId;

void wakeup() {
    if (!controller.getClientController()->isConnected() || controller.getSystemInfo().protocolMismatch || !controller.isReady())
        return;
    controller.getUI()->changeScreen(ScreenId::Brew);
    controller.deactivate();
    controller.setMode(MODE_BREW);
}

void menu() {
    controller.deactivate();
    controller.setMode(MODE_BREW);
    controller.getUI()->changeScreen(ScreenId::Menu);
}

void brewScreen() {
    controller.getUI()->changeScreen(ScreenId::Brew);
    controller.deactivate();
    controller.setMode(MODE_BREW);
}

void steamScreen() {
    controller.getUI()->changeScreen(ScreenId::Steam);
    if (!controller.getSystemInfo().capabilities.dualBoiler)
        controller.setMode(MODE_STEAM);
    controller.deactivate();
}

void waterScreen() {
    controller.getUI()->changeScreen(ScreenId::Water);
    controller.setMode(MODE_WATER);
    controller.deactivate();
}

void grindScreen() {
    controller.getUI()->changeScreen(ScreenId::Grind);
    controller.setMode(MODE_GRIND);
    controller.deactivate();
}

void infoScreen() { controller.getUI()->changeScreen(ScreenId::Info); }

void profilesScreen() { controller.getUI()->onProfileSwitch(); }

void standby() { controller.activateStandby(); }

void welcomeContinue() { controller.getUI()->onWelcomeContinue(); }

void brewStart() { controller.activate(); }

void brewCancel() {
    controller.deactivate();
    controller.clear();
}

void flush() {
    controller.onFlush();
    controller.getUI()->onTouchFlushStart();
}

// No pointer-lift release here: the finger is already up when a tap lands, which would end a "Hold" flush at once.
// A "Hold" flush started by a tap runs until Stop on the Status screen or the controller's 60 s cap.
void flushTap() { controller.onFlush(); }

void tare() {
    SmartDose.onTare(true);
    SmartDose.onTare(false);
    controller.getClientController()->tare();
    controller.getClientController()->tareHardwareScale();
    BLEScales.tare();
}

// Re-render now: the Smart Dose glyph changes state and no event announces it (idle renders are 2.5 s apart).
void setDose() {
    SmartDose.setDose();
    controller.getUI()->markDirty();
}

void adjust() { controller.getUI()->changeBrewScreenMode(BrewMode::Adjust); }

void adjustAccept() { controller.getUI()->changeBrewScreenMode(BrewMode::Ready); }

void profileSave() {
    controller.onProfileSave();
    controller.getUI()->markProfileClean();
    controller.getUI()->changeBrewScreenMode(BrewMode::Ready);
}

void profileSaveAsNew() {
    controller.onProfileSaveAsNew();
    controller.getUI()->markProfileClean();
    controller.getUI()->changeBrewScreenMode(BrewMode::Ready);
}

void brewTempLower() {
    controller.getUI()->markProfileDirty();
    controller.lowerTemp();
}

void brewTempRaise() {
    controller.getUI()->markProfileDirty();
    controller.raiseTemp();
}

void brewTargetLower() {
    controller.getUI()->markProfileDirty();
    controller.lowerBrewTarget();
}

void brewTargetRaise() {
    controller.getUI()->markProfileDirty();
    controller.raiseBrewTarget();
}

void targetToggle() {
    controller.onTargetToggle();
    controller.getUI()->markDirty();
}

// Re-render now: the profile changes without a controller event (target row, hero and Save buttons follow).
void volumetricDelete() {
    controller.getUI()->onVolumetricDelete();
    controller.getUI()->markDirty();
}

void warningBack() { controller.cancelBrewConfirm(); }

void warningIgnore() {
    controller.getUI()->setBrewConfirmVisible(false);
    controller.activate(true);
}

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

void simpleProcessToggle() {
    const ScreenId screen = controller.getUI()->getCurrentScreen();
    if (controller.getSystemInfo().capabilities.dualBoiler && screen == ScreenId::Steam) {
        controller.toggleSteamHeater();
        controller.getUI()->markDirty();
        return;
    }
    if (controller.getSystemInfo().capabilities.dualBoiler && screen == ScreenId::Water) {
        controller.toggleWaterValve();
        controller.getUI()->markDirty();
        return;
    }
    if (controller.getMode() != MODE_STEAM) {
        controller.isActive() ? controller.deactivate() : controller.activate();
        controller.getUI()->markDirty();
    }
}

// Reads the live setting rather than the last render's copy, so a change made from the web in between is not undone.
void grindMode(bool byWeight) {
    const bool current = controller.isVolumetricAvailable() && controller.getSettings().isVolumetricTarget();
    if (byWeight != current)
        targetToggle();
}

void grindTargetLower() { controller.lowerGrindTarget(); }

void grindTargetRaise() { controller.raiseGrindTarget(); }

void grindToggle() {
    controller.isGrindActive() ? controller.deactivateGrind() : controller.activateGrind();
    controller.getUI()->markDirty();
}

void profileLoad() { controller.getUI()->onProfileSelect(); }

void previousProfile() { controller.getUI()->onPreviousProfile(); }

void nextProfile() { controller.getUI()->onNextProfile(); }

void profileDetailToggle() { controller.getUI()->onProfileDetailToggle(); }

void restart() { ESP.restart(); }

} // namespace anita::actions
