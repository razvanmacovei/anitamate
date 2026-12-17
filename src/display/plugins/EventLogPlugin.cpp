#include "EventLogPlugin.h"
#include "ShotHistoryPlugin.h"

#include <display/core/Controller.h>
#include <display/core/EventLog.h>
#include <LittleFS.h>
#include <display/core/PluginManager.h>
#include <display/core/constants.h>
#include <display/core/process/BrewProcess.h>
#include <display/models/profile.h>
#include <version.h>
#ifndef GAGGIMATE_SIM
#include <display/plugins/BLEScalePlugin.h>
#include <esp_heap_caps.h>
#include <esp_system.h>
#endif

namespace {
const char *modeName(int mode) {
    switch (mode) {
    case MODE_STANDBY:
        return "standby";
    case MODE_BREW:
        return "brew";
    case MODE_STEAM:
        return "steam";
    case MODE_WATER:
        return "water";
    case MODE_GRIND:
        return "grind";
    default:
        return "?";
    }
}

const char *exitName(PhaseExitReason r) {
    switch (r) {
    case PhaseExitReason::TARGET_VOLUMETRIC:
        return "weight target";
    case PhaseExitReason::TARGET_PRESSURE:
        return "pressure target";
    case PhaseExitReason::TARGET_FLOW:
        return "flow target";
    case PhaseExitReason::TARGET_PUMPED:
        return "pumped target";
    case PhaseExitReason::DURATION:
        return "time";
    case PhaseExitReason::SAFETY:
        return "safety timeout";
    case PhaseExitReason::ABORTED:
        return "stopped by hand";
    case PhaseExitReason::HOLD_RELEASED:
        return "button released";
    case PhaseExitReason::TARGET_RATIO:
        return "ratio target";
    default:
        return "unknown";
    }
}

#ifndef GAGGIMATE_SIM
const char *resetName(esp_reset_reason_t r) {
    switch (r) {
    case ESP_RST_POWERON:
        return "power on";
    case ESP_RST_SW:
        return "restart (software)";
    case ESP_RST_PANIC:
        return "CRASH (panic)";
    case ESP_RST_INT_WDT:
        return "CRASH (interrupt watchdog)";
    case ESP_RST_TASK_WDT:
        return "CRASH (task watchdog)";
    case ESP_RST_WDT:
        return "CRASH (watchdog)";
    case ESP_RST_BROWNOUT:
        return "brownout (power dipped)";
    case ESP_RST_DEEPSLEEP:
        return "wake from sleep";
    case ESP_RST_EXT:
        return "reset pin";
    default:
        return "unknown";
    }
}
#endif

// A restart the firmware asked for (an installed update, Save and restart): set just before it, read on the next boot.
// The ESP32-S3 with the RGB panel often finishes such a restart through the watchdog, which the reset reason alone would
// call a crash. RTC memory survives the reset, not a power cut. Cleared if no restart follows within a few seconds.
constexpr uint32_t RESTART_MAGIC = 0xA17A0001u;
#ifndef GAGGIMATE_SIM
RTC_NOINIT_ATTR uint32_t s_restartMarker;
#else
uint32_t s_restartMarker;
#endif
unsigned long s_restartMarkedAt = 0;

void markRestart(const char *why) {
    eventLog.info("restart: %s", why);
    eventLog.loop(true); // on flash before the reset
    s_restartMarker = RESTART_MAGIC;
    s_restartMarkedAt = millis() ? millis() : 1;
}
} // namespace

void EventLogPlugin::setup(Controller *controller, PluginManager *pluginManager) {
    this->controller = controller;
    eventLog.begin(&LittleFS);
#ifndef GAGGIMATE_SIM
    const esp_reset_reason_t rr = esp_reset_reason();
    const bool asked = s_restartMarker == RESTART_MAGIC && rr != ESP_RST_POWERON && rr != ESP_RST_BROWNOUT;
    s_restartMarker = 0;
    const bool crash = !asked && (rr == ESP_RST_PANIC || rr == ESP_RST_INT_WDT || rr == ESP_RST_TASK_WDT ||
                                  rr == ESP_RST_WDT || rr == ESP_RST_BROWNOUT);
    if (asked)
        eventLog.info("boot: after the requested restart (reset %s), firmware %s", resetName(rr), BUILD_GIT_VERSION);
    else
        eventLog.add(crash ? EventLog::Level::Error : EventLog::Level::Info, "boot: %s, firmware %s", resetName(rr),
                     BUILD_GIT_VERSION);
#else
    eventLog.info("boot: simulator, firmware %s", BUILD_GIT_VERSION);
#endif

    pluginManager->on("controller:bluetooth:connect", [](Event const &) { eventLog.info("controller: connected"); });
    pluginManager->on("controller:bluetooth:disconnect",
                      [](Event const &) { eventLog.warn("controller: link lost"); });
    pluginManager->on("controller:protocol:mismatch",
                      [](Event const &) { eventLog.error("controller: version mismatch, update needed"); });
    pluginManager->on("controller:error", [this](Event const &) {
        eventLog.error("controller error %d: %s", this->controller->getError(),
                       this->controller->getSystemStateMessage().c_str());
    });
    pluginManager->on("controller:wifi:connect", [](Event const &) { eventLog.info("wifi: connected"); });
    pluginManager->on("controller:wifi:disconnect", [](Event const &) { eventLog.warn("wifi: lost"); });
    pluginManager->on("controller:mode:change",
                      [](Event const &e) { eventLog.info("mode: %s", modeName(e.getInt("value"))); });
    pluginManager->on("controller:autotune:start", [](Event const &) { eventLog.info("autotune: started"); });
    pluginManager->on("controller:autotune:result", [](Event const &) { eventLog.info("autotune: new PID saved"); });
    pluginManager->on("controller:autotune:failed", [](Event const &) { eventLog.warn("autotune: failed, PID kept"); });
    pluginManager->on("ota:update:start",
                      [](Event const &e) { eventLog.info("update: started (%s)", e.getString("component").c_str()); });
    pluginManager->on("ota:update:end", [](Event const &) { eventLog.info("update: finished"); });
    // the update has written the new firmware and restarts within a second
    // a shot and settings changed on the screen wait for it to go dark (core/FlashGate.h): write them before the
    // reset, the shot first (its history number is among the settings)
    pluginManager->on("ota:update:phase", [controller](Event const &e) {
        if (e.getInt("phase") == 4) { // PHASE_FINISHED (lib/OTA GitHubOTA.h)
            ShotHistory.writePendingShot();
            controller->getSettings().save(true);
            markRestart("update installed");
        }
    });
    pluginManager->on("system:restart", [controller](Event const &) {
        ShotHistory.writePendingShot();
        controller->getSettings().save(true);
        markRestart("asked from the web app");
    });
    pluginManager->on("settings:changed", [](Event const &) { eventLog.info("settings: saved"); });
    pluginManager->on("profiles:profile:select",
                      [](Event const &e) { eventLog.info("profile: selected %s", e.getString("id").c_str()); });
}

void EventLogPlugin::pollProcess() {
    std::lock_guard<std::recursive_mutex> guard(controller->getProcessLock());
    Process *p = controller->getProcess();
    const bool active = p != nullptr && p->isActive();
    if (active && !wasActive) {
        activeType = p->getType();
        if (activeType == MODE_BREW) {
            auto *bp = static_cast<BrewProcess *>(p);
            eventLog.info("shot: started, %s%s", bp->profile.label.c_str(), bp->profile.utility ? " (utility)" : "");
        } else {
            eventLog.info("process: %s started", modeName(activeType));
        }
    } else if (!active && wasActive) {
        Process *last = p != nullptr ? p : controller->getLastProcess();
        if (activeType == MODE_BREW && last != nullptr && last->getType() == MODE_BREW) {
            auto *bp = static_cast<BrewProcess *>(last);
            const unsigned long end = bp->finished > 0 ? bp->finished : millis();
            const float secs = bp->processStarted > 0 && end >= bp->processStarted ? (end - bp->processStarted) / 1000.0f : 0;
            const PhaseExitReason why =
                bp->processPhase == ProcessPhase::FINISHED ? bp->lastExitReason : PhaseExitReason::ABORTED;
            eventLog.info("shot: ended after %.1f s, %.1f g, %s", secs, bp->currentVolume, exitName(why));
        } else {
            eventLog.info("process: %s ended", modeName(activeType));
        }
    }
    wasActive = active;
}

void EventLogPlugin::pollScale() {
#ifndef GAGGIMATE_SIM
    const bool connected = BLEScales.isConnected();
    if (connected != scaleWasConnected) {
        if (connected)
            eventLog.info("scale: connected (%s)", BLEScales.getName().c_str());
        else
            eventLog.warn("scale: disconnected");
    }
    scaleWasConnected = connected;
#endif
}

void EventLogPlugin::pollHeap() {
#ifndef GAGGIMATE_SIM
    const size_t freeInt = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    if (!heapLow && freeInt < 16 * 1024) {
        heapLow = true;
        eventLog.warn("memory: low, %u bytes internal free", static_cast<unsigned>(freeInt));
    } else if (heapLow && freeInt > 24 * 1024) {
        heapLow = false;
    }
#endif
}

void EventLogPlugin::loop() {
    const unsigned long now = millis();
    if (s_restartMarkedAt != 0 && now - s_restartMarkedAt > 10000) { // no restart came (an update with nothing new)
        s_restartMarker = 0;
        s_restartMarkedAt = 0;
    }
    if (now - lastPoll >= 250) {
        lastPoll = now;
        pollProcess();
        pollScale();
        pollHeap();
    }
    eventLog.loop();
}
