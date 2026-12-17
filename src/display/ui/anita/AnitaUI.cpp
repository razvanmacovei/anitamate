#include "AnitaUI.h"

#include <display/core/EventLog.h>
#include <display/core/FlashGate.h>
#include <display/core/GrindAdvisor.h>

#include "Actions.h"
#include "PanelFb.h"
#include "theme.h"
#include <WiFi.h>
#include <algorithm>
#include <cmath>
#include <display/core/Controller.h>
#include <display/core/process/BrewProcess.h>
#include <display/core/process/Process.h>
#include <display/plugins/BLEScalePlugin.h>
#include <display/plugins/CleaningSchedulePlugin.h>
#include <display/plugins/SmartDosePlugin.h>
#include <esp32-hal-psram.h>
#include <utility>
#include <version.h>
#if defined(ESP_PLATFORM) && !defined(GAGGIMATE_SIM)
#include <esp_heap_caps.h>
#include <esp_timer.h>
#endif
#ifdef ANITA_ANIM_BENCH
#include "bench/AnimBench.h"
#endif

using anita::ScreenId;
using anita::ViewModel;

static_assert(static_cast<int>(SYSTEM_STARTING) == static_cast<int>(anita::SystemState::Starting), "SystemState");
static_assert(static_cast<int>(SYSTEM_WAITING_CONTROLLER) == static_cast<int>(anita::SystemState::WaitingController),
              "SystemState");
static_assert(static_cast<int>(SYSTEM_READY) == static_cast<int>(anita::SystemState::Ready), "SystemState");
static_assert(static_cast<int>(SYSTEM_UPDATING) == static_cast<int>(anita::SystemState::Updating), "SystemState");
static_assert(static_cast<int>(SYSTEM_AUTOTUNING) == static_cast<int>(anita::SystemState::Autotuning), "SystemState");
static_assert(static_cast<int>(SYSTEM_PROTOCOL_MISMATCH) == static_cast<int>(anita::SystemState::ProtocolMismatch),
              "SystemState");
static_assert(static_cast<int>(SYSTEM_ERROR) == static_cast<int>(anita::SystemState::Error), "SystemState");

namespace {

// Timings of the v3 day (spec v3.3, v3.8 open decision 4)
constexpr unsigned long AWAKE_MS = 8000;       // the woken clock falls back asleep
constexpr unsigned long REST_MS = 5 * 60000;   // the ready brew screen rests
constexpr unsigned long SEARCH_MS = 12000;     // a scale search or Wi-Fi reconnect shows as searching
constexpr float P_REST = 0.36f;                // the open, resting flower: reach 136 px
constexpr float TURN = 1.2f * 3.14159265f / 180; // rad/s
constexpr float BREATH_T = 4.0f;
constexpr float GROW = 0.7f;

inline float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
inline float smooth01(float a, float b, float v) {
    const float x = clampf((v - a) / (b - a), 0, 1);
    return x * x * (3 - 2 * x);
}
inline float eio(float x) { // ease-in-out cubic
    x = clampf(x, 0, 1);
    return x < 0.5f ? 4 * x * x * x : 1 - powf(-2 * x + 2, 3) / 2;
}

// True while any pointer input device (the touch panel) is pressed.
bool pointerPressed() {
    for (lv_indev_t *indev = lv_indev_get_next(nullptr); indev != nullptr; indev = lv_indev_get_next(indev)) {
        if (lv_indev_get_type(indev) == LV_INDEV_TYPE_POINTER && indev->proc.state == LV_INDEV_STATE_PRESSED)
            return true;
    }
    return false;
}

// Pixels LVGL rendered (stats line).
uint32_t g_renderedPx = 0;
void monitorCb(lv_disp_drv_t *, uint32_t, uint32_t px) { g_renderedPx += px; }

inline uint64_t nowUs() {
#if defined(ESP_PLATFORM) && !defined(GAGGIMATE_SIM)
    return esp_timer_get_time();
#else
    return static_cast<uint64_t>(::micros());
#endif
}

} // namespace

AnitaUI::AnitaUI(Controller *controller, Driver *driver, PluginManager *pluginManager)
    : panelDriver(driver), controller(controller), pluginManager(pluginManager) {
#ifdef ANITA_ANIM_BENCH
    // env:display-anim-bench: the animation benchmark owns the panel instead of the UI's render task.
    taskHandle = anita::bench::start(panelDriver, controller->getSettings().getMainBrightness());
    return;
#endif
    setupPanel();
    xTaskCreatePinnedToCore(loopTask, "AnitaUI::loop", configMINIMAL_STACK_SIZE * 6, this, 1, &taskHandle, 1);
}

void AnitaUI::init() {
    profileManager = controller->getProfileManager();
    auto triggerRender = [this](Event const &) { rerender = true; };
    pluginManager->on("boiler:currentTemperature:change", triggerRender);
    pluginManager->on("boiler:pressure:change", triggerRender);
    pluginManager->on("boiler:targetTemperature:change", triggerRender);
    pluginManager->on("boiler:targetSteamTemperature:change", triggerRender);
    pluginManager->on("controller:targetVolume:change", triggerRender);
    pluginManager->on("controller:targetDuration:change", triggerRender);
    pluginManager->on("controller:grindDuration:change", triggerRender);
    pluginManager->on("controller:grindVolume:change", triggerRender);
    pluginManager->on("controller:grind:end", triggerRender);
    pluginManager->on("controller:grind:start", triggerRender);
    pluginManager->on("controller:process:end", triggerRender);
    pluginManager->on("controller:process:start", triggerRender);
    pluginManager->on("boiler:steamHeater:activate", triggerRender);
    pluginManager->on("boiler:steamHeater:deactivate", triggerRender);
    pluginManager->on("controller:mode:change", [this](Event const &event) {
        const int previous = mode;
        mode = event.getInt("value");
        if (previewActive || mode < MODE_STANDBY || mode > MODE_GRIND)
            return;
        if (mode == MODE_STANDBY) {
            awake = false; // power off goes straight to the always-on clock (round 8)
            changeScreen(ScreenId::Standby);
        } else if (previous == MODE_STANDBY || landOnMenu) {
            if (previous == MODE_STANDBY)
                careCheckPending = true; // the cleaning reminder, once per power on
            landOnMenu = false; // power on lands on the menu, heating in Brew mode (round 6)
            changeScreen(ScreenId::Menu);
        } else if (currentScreen != ScreenId::Menu && currentScreen != ScreenId::Info && currentScreen != ScreenId::Settings) {
            changeScreen(screenForMode(mode)); // the steam switch, a mode set from the web
        }
    });
    pluginManager->on("settings:changed", [this](Event const &) {
        networkDirty = true;
        rerender = true;
        appliedBrightness = -1;
        if (welcomeActive && controller->getSettings().isSetupDone())
            onWelcomeContinue();
    });
    pluginManager->on("controller:brew:start", [this](Event const &) {
        // A shot stopped before the next render is never seen active: note the start here (any task), and the UI task
        // counts it as started on its next render, before it reads the new process, so its end still sets doneAt
        // instead of leaving the Done screen stuck, and the last shot is never taken to end a second time.
        brewStartPending = true;
        brewConfirmVisible = false;
        if (flushReturn == ScreenId::Count)
            flushReturn = currentScreen == ScreenId::Menu ? ScreenId::Menu : ScreenId::Brew;
        changeScreen(ScreenId::Status);
    });
    pluginManager->on("controller:brew:clear", [this](Event const &) {
        // Also when the Status screen is only requested: a start and clear inside one render must not leave the panel
        // on an empty Status screen. A flush goes back where it was started.
        const ScreenId back = lastProcessUtility && flushReturn != ScreenId::Count ? flushReturn : ScreenId::Brew;
        flushReturn = ScreenId::Count;
        if (currentScreen == ScreenId::Status || targetScreen == ScreenId::Status)
            changeScreen(mode == MODE_STANDBY ? ScreenId::Standby : back);
    });
    pluginManager->on("controller:bluetooth:waiting", triggerRender);
    pluginManager->on("controller:brew:confirm", [this](Event const &) {
        if (currentScreen != ScreenId::Brew)
            changeScreen(ScreenId::Brew);
        setBrewConfirmVisible(true);
    });
    pluginManager->on("controller:brew:confirm:cancel", [this](Event const &) { setBrewConfirmVisible(false); });
    pluginManager->on("controller:bluetooth:connect", [this](Event const &) {
        if (currentScreen == ScreenId::Standby && !controller->getSystemInfo().protocolMismatch && !initialized) {
            if (controller->getSettings().getStartupMode() == MODE_BREW)
                changeScreen(ScreenId::Menu);
        }
        initialized = true;
        rerender = true;
    });
    pluginManager->on("controller:bluetooth:disconnect", triggerRender);
    pluginManager->on("controller:wifi:connect", [this](Event const &event) {
        apActive = event.getInt("AP");
        networkDirty = true;
        wifiSearchUntil = 0;
        rerender = true;
    });
    pluginManager->on("controller:wifi:disconnect", [this](Event const &) {
        networkDirty = true;
        rerender = true;
    });
    pluginManager->on("ota:update:start", [this](Event const &) {
        otaProgress = 0;
        rerender = true;
        changeScreen(ScreenId::Standby);
    });
    pluginManager->on("ota:update:progress", [this](Event const &event) {
        const int progress = event.getInt("progress");
        if (progress != otaProgress) {
            otaProgress = progress;
            rerender = true;
        }
    });
    pluginManager->on("ota:update:phase", [this](Event const &) {
        otaProgress = 0;
        rerender = true;
    });
    pluginManager->on("ota:update:end", [this](Event const &) {
        otaProgress = -1;
        rerender = true;
        changeScreen(ScreenId::Standby);
    });
    pluginManager->on("ota:update:status", [this](Event const &event) {
        rerender = true;
        updateAvailable = event.getInt("value");
    });
    pluginManager->on("controller:error", [this](Event const &) { rerender = true; });
    pluginManager->on("scale:scan:complete", [this](Event const &event) {
        if (event.getInt("count") == 0 && scaleSearchUntil != 0 && ::millis() < scaleSearchUntil + 2000)
            scanEmpty = true;
        rerender = true;
    });
    pluginManager->on("controller:autotune:failed", [this](Event const &) {
        tuneFailed = true;
        rerender = true;
    });
    pluginManager->on("controller:protocol:mismatch", [this](Event const &) { rerender = true; });
    pluginManager->on("controller:autotune:start", [this](Event const &) { changeScreen(ScreenId::Standby); });
    pluginManager->on("controller:autotune:result", [this](Event const &) { changeScreen(ScreenId::Standby); });

    pluginManager->on("profiles:profile:select", [this](Event const &) {
        reloadProfiles();
        rerender = true;
    });
    pluginManager->on("profiles:profile:favorite", [this](Event const &) { reloadProfiles(); });
    pluginManager->on("profiles:profile:unfavorite", [this](Event const &) { reloadProfiles(); });
    pluginManager->on("profiles:profile:save", [this](Event const &) { reloadProfiles(); });
    pluginManager->on("controller:volumetric-measurement:active:change", [=](Event const &event) {
        const double newWeight = event.getFloat("value");
        if (round(newWeight * 10.0) != round(activeWeight * 10.0)) {
            activeWeight = newWeight;
            rerender = true;
        }
    });
    // Task names cap at 15 chars. SD + JSON need the stack headroom.
    xTaskCreatePinnedToCore(profileLoopTask, "UI::profiles", configMINIMAL_STACK_SIZE * 6, this, 1, &profileTaskHandle, 0);
}

void AnitaUI::setupPanel() {
    anita::theme::init();
    // The persistent screen: ground and Bloom, the screen's words (content, created per screen), arcs, disc.
    scr = lv_obj_create(nullptr);
    lv_obj_remove_style_all(scr);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(scr, lv_color_black(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_add_event_cb(scr, gestureCb, LV_EVENT_GESTURE, this);
    bloom.create(scr);
    arcs.create(scr);
    disc.create(scr);
    disc2.create(scr);
    disc2.setCenterX(294);
    lv_scr_load(scr);
    errors.create(lv_layer_top());
    holdRing.create(lv_layer_top());
    screenContext.shots = &shots;
    screenContext.disc = &disc;
    screenContext.disc2 = &disc2;
    // Mains switch: the clock, awake (GaggiMate's Startup mode Standby). First run: the welcome screen.
    welcomeActive = !controller->getSettings().isSetupDone();
    targetScreen = welcomeActive ? ScreenId::Welcome : ScreenId::Standby;
    awake = true;
    fillViewModel(vm);
    handleScreenChange();
    directFb = anita::panelfb::enableDirectMode();
    lv_disp_get_default()->driver->monitor_cb = monitorCb;
    bloom.setFrameBuffer(directFb);
    applyRotation();
    lv_task_handler();
    delay(100);
    applyBrightness();
}

// ---- Loop ----

void AnitaUI::loop() {
    const uint64_t t0 = nowUs();
    const unsigned long now = ::millis();
    const unsigned long diff = now - lastRender;

#ifdef ANITA_BLOOM_DEMO
    const bool active = true;
#else
    const bool active = controller->isActive();
#endif
    if ((active && diff > anita::RERENDER_INTERVAL_ACTIVE) || diff > anita::RERENDER_INTERVAL_IDLE)
        rerender = true;
    if (messageUntil != 0 && now >= messageUntil) {
        messageUntil = 0;
        message[0] = '\0';
        rerender = true;
    }

    if (rerender) {
        rerender = false;
        lastRender = now;
        if (!previewActive) {
            const ScreenId forced = systemScreen();
            if (forced != ScreenId::Count && forced != targetScreen)
                changeScreen(forced);
            else if (forced == ScreenId::Count && currentScreen == ScreenId::Error && targetScreen == ScreenId::Error)
                changeScreen(mode == MODE_STANDBY ? ScreenId::Standby : screenForMode(mode)); // the problem went away
            startedThisFrame = brewStartPending.exchange(false); // before the process is read, on this task
            if (careCheckPending.exchange(false))
                checkCare();
            fillViewModel(vm);
            updateShotRecorder();
            trackMoments(now);
            fillLocal(vm, now);
            collectErrors();
#ifdef ANITA_BLOOM_DEMO
            demo(now);
#endif
        }
        handleScreenChange();
        if (screen)
            screen->update(vm);
        applyBrightness();
        applyRotation();
    }

    if (errors.visible() != popupShown) // closed with its X
        updateBloomBuffer();
    animate(now);
    const uint64_t tl = nowUs();
    lv_task_handler();
    statLvglUs += nowUs() - tl;
    statBusyUs += nowUs() - t0;
    logStats(now);
}

// The always-on clock: asleep the standby brightness (the "Standby display" setting; 0 = black), awake the main one.
void AnitaUI::applyBrightness() {
    if (previewActive)
        return;
    const ::Settings &settings = controller->getSettings();
    const bool asleep = currentScreen == ScreenId::Standby && !awake && vm.system.state == anita::SystemState::Ready;
    flashgate::setScreenDark(asleep); // flash writes that can wait, wait for this (core/FlashGate.h)
    const int level = asleep ? settings.getStandbyBrightness() : settings.getMainBrightness();
    if (level != appliedBrightness) {
        appliedBrightness = level;
        setBrightness(level);
    }
}

// The "Rotate screen 180°" setting (Settings screen, web app): applied when it changes, between refreshes.
void AnitaUI::applyRotation() {
    const bool want = controller->getSettings().isDisplayRotated();
    if (want == rotated)
        return;
    rotated = want;
    anita::panelfb::setRotated(want);
    updateBloomBuffer();
}

// The Bloom writes straight into the panel's frame buffer (mirrored when the screen is turned) only when nothing is
// drawn over it that LVGL does not know of: no popup on the top layer. Otherwise it invalidates through LVGL like
// every other widget, which redraws and copies most of the screen each frame.
void AnitaUI::updateBloomBuffer() {
    popupShown = errors.visible();
    bloom.setFrameBuffer(popupShown || holdRing.shown() ? nullptr : directFb, rotated);
}

// The cleaning reminder (owner, after Lukas's schedule: backflush every 60 coffees, descale every 180): only when the
// machine is turned on, as a popup the X dismisses until the next power on. The warnings themselves are set to Ignore,
// so nothing nags on the top line or asks to confirm a shot.
void AnitaUI::checkCare() {
    const Settings &settings = controller->getSettings();
    char msg[120];
    if (CleaningSchedulePlugin::isBackflushDue(settings)) {
        snprintf(msg, sizeof msg, "%d coffees since the last one. Run [Utility] Backflush when you can, or tap X.",
                 settings.getShotsSinceBackflush());
        showError("Backflush due", msg);
    }
    if (CleaningSchedulePlugin::isDescalingDue(settings)) {
        snprintf(msg, sizeof msg, "%d coffees since the last one. Run [Utility] Descale when you can, or tap X.",
                 settings.getShotsSinceDescaling());
        showError("Descaling due", msg);
    }
}

void AnitaUI::showError(const char *title, const char *message) {
    if (errors.push(title, message)) {
        wake();
        updateBloomBuffer();
    }
}

// Errors that arrive as state or plugin events: a warning set to "error" level as it appears, a scale search that
// found nothing, a heater tuning that failed.
void AnitaUI::collectErrors() {
    struct W {
        anita::Warning w;
        const char *title, *message;
    };
    static const W TEXTS[] = {
        {anita::Warning::Water, "Water tank empty", "Fill the tank before you brew."},
        {anita::Warning::Flush, "Flush first", "Run some water through the group before the shot."},
        {anita::Warning::Switch, "Check the switch", "The brew switch is on. Turn it off, then start from the screen."},
        {anita::Warning::ScaleConnected, "Scale not connected", "Wake the scale and tap its icon at the top. Without it the weight is estimated from the pump."},
        {anita::Warning::ScaleBattery, "Scale battery low", "Charge the scale soon."},
        {anita::Warning::Temperature, "Temperature not steady", "Wait a moment for the boiler to settle."},
        {anita::Warning::Clean, "Time to clean", "Backflush or descale the machine."},
    };
    for (const W &t : TEXTS) {
        const int i = static_cast<int>(t.w);
        const bool on = vm.warnings.isError(t.w);
        if (on && !warningError[i])
            showError(t.title, t.message);
        warningError[i] = on;
    }
    if (scanEmpty.exchange(false))
        showError("No scale found", "Wake the scale, keep it close, and tap the scale icon again.");
    if (tuneFailed.exchange(false))
        showError("Heater tuning failed", "The old settings are kept. Try again with the machine cold.");
}

void AnitaUI::loopProfiles() {
    if (!profileLoaded) {
        // Build into locals and swap under the lock; the UI task reads these concurrently (GM-147). Stable order:
        // the favourites as saved, the selected profile in front only when it is not one (spec 7.2).
        const auto favoritedIds = profileManager->getFavoritedProfiles();
        const String selected = controller->getSettings().getSelectedProfile();
        std::vector<String> ids;
        ids.reserve(favoritedIds.size() + 1);
        if (std::find(favoritedIds.begin(), favoritedIds.end(), selected) == favoritedIds.end())
            ids.emplace_back(selected);
        for (const auto &id : favoritedIds)
            if (std::find(ids.begin(), ids.end(), id) == ids.end())
                ids.emplace_back(id);
        std::vector<Profile> profiles;
        std::vector<String> validIds;
        profiles.reserve(ids.size());
        validIds.reserve(ids.size());
        for (const auto &profileId : ids) {
            Profile profile{};
            if (!profileManager->loadProfile(profileId, profile)) {
                ESP_LOGW("AnitaUI", "Skipping unreadable profile %s", profileId.c_str());
                continue;
            }
            profiles.emplace_back(std::move(profile));
            validIds.emplace_back(profileId);
        }
        {
            std::lock_guard<std::mutex> guard(profilesMutex);
            favoritedProfileIds = std::move(validIds);
            favoritedProfiles = std::move(profiles);
            const int count = static_cast<int>(favoritedProfileIds.size());
            currentProfileIdx = count == 0 ? 0 : std::min(currentProfileIdx, count - 1);
        }
        profileLoaded = 1;
        rerender = true;
    }
}

int AnitaUI::selectedIndexLocked() const {
    const String selected = controller->getSettings().getSelectedProfile();
    for (size_t i = 0; i < favoritedProfileIds.size(); i++)
        if (favoritedProfileIds[i] == selected)
            return static_cast<int>(i);
    return 0;
}

ScreenId AnitaUI::screenForMode(int m) const {
    switch (m) {
    case MODE_BREW:
        return ScreenId::Brew;
    case MODE_GRIND:
        return ScreenId::Grind;
    case MODE_STEAM:
        return ScreenId::Steam;
    case MODE_WATER:
        return ScreenId::Water;
    default:
        return ScreenId::Standby;
    }
}

// Screens the system state forces: problems on the Error screen, update and tuning progress on Standby.
ScreenId AnitaUI::systemScreen() const {
    if (welcomeActive)
        return ScreenId::Count;
    if (controller->isUpdating() || controller->isAutotuning())
        return ScreenId::Standby;
    if (showErrorScreen() || controller->getSystemInfo().protocolMismatch)
        return ScreenId::Error;
    if (controller->getSystemState() == SYSTEM_WAITING_CONTROLLER && initialized)
        return ScreenId::Error;
    return ScreenId::Count;
}

void AnitaUI::onWelcomeContinue() {
    welcomeActive = false;
    changeScreen(mode == MODE_STANDBY ? ScreenId::Standby : ScreenId::Menu);
}

void AnitaUI::changeScreen(ScreenId target) {
    if (previewActive)
        return;
    targetScreen = welcomeActive ? ScreenId::Welcome : target;
    if (target != ScreenId::Brew)
        brewMode = anita::BrewMode::Ready;
    rerender = true;
}

void AnitaUI::restartShot() {
    reloadScreen = true;
    bl.tweenFrom = bl.p; // from where Done left the flower into the bud, as from Brew
    bl.tweenAt = ::millis();
    bl.tweenMs = 450;
    bl.grams = 0;
    bl.gramsV = 0;
    changeScreen(ScreenId::Status);
}

void AnitaUI::changeBrewScreenMode(anita::BrewMode newMode) {
    brewMode = newMode;
    rerender = true;
}

void AnitaUI::onProfileSwitch() {
    {
        std::lock_guard<std::mutex> guard(profilesMutex);
        currentProfileIdx = selectedIndexLocked();
    }
    changeScreen(ScreenId::Profiles);
}

void AnitaUI::onPickerStep(int dir) {
    std::lock_guard<std::mutex> guard(profilesMutex);
    const int n = static_cast<int>(favoritedProfileIds.size());
    if (n > 0)
        currentProfileIdx = (currentProfileIdx + n + dir) % n;
    rerender = true;
}

void AnitaUI::onNextProfile() {
    String id;
    {
        std::lock_guard<std::mutex> guard(profilesMutex);
        const int n = static_cast<int>(favoritedProfileIds.size());
        if (n < 2)
            return;
        id = favoritedProfileIds[(selectedIndexLocked() + 1) % n];
    }
    profileDirty = false;
    profileManager->selectProfile(id);
    rerender = true;
}

void AnitaUI::onPreviousProfile() {
    String id;
    {
        std::lock_guard<std::mutex> guard(profilesMutex);
        const int n = static_cast<int>(favoritedProfileIds.size());
        if (n < 2)
            return;
        id = favoritedProfileIds[(selectedIndexLocked() + n - 1) % n];
    }
    profileDirty = false;
    profileManager->selectProfile(id);
    rerender = true;
}

void AnitaUI::onProfileSelect() {
    String id;
    {
        std::lock_guard<std::mutex> guard(profilesMutex);
        if (currentProfileIdx >= 0 && currentProfileIdx < static_cast<int>(favoritedProfileIds.size()))
            id = favoritedProfileIds[currentProfileIdx];
    }
    if (!id.isEmpty() && id != controller->getSettings().getSelectedProfile()) {
        if (!profileManager->selectProfile(id)) {
            reloadProfiles();
            return;
        }
        profileDirty = false;
    }
    changeScreen(ScreenId::Brew);
}

// ---- v3 UI state ----

void AnitaUI::onPowerOn() {
    landOnMenu = true;
    awake = true;
    message[0] = '\0';
}

void AnitaUI::onPowerOff() {
    awake = false;
    message[0] = '\0';
    changeScreen(ScreenId::Standby);
}

void AnitaUI::wake() {
    awake = true;
    rerender = true;
}

void AnitaUI::openInfo() {
    if (currentScreen != ScreenId::Info)
        infoFrom = currentScreen;
    changeScreen(ScreenId::Info);
}

void AnitaUI::closeInfo() {
    if (mode == MODE_STANDBY) {
        changeScreen(ScreenId::Standby);
        return;
    }
    const ScreenId f = infoFrom;
    changeScreen(f == ScreenId::Brew || f == ScreenId::Steam || f == ScreenId::Water || f == ScreenId::Grind ? f
                                                                                                           : ScreenId::Menu);
}

void AnitaUI::onWifiSearch() {
    wifiSearchUntil = ::millis() + SEARCH_MS;
    rerender = true;
}

void AnitaUI::onScaleSearch() {
    scaleSearchUntil = ::millis() + SEARCH_MS;
    rerender = true;
}

void AnitaUI::onTare() {
    tareAt = ::millis();
    rerender = true;
}

void AnitaUI::showNextWarning() {
    static const char *const NAMES[] = {"Water low", "Flush first", "Check the switch", "Scale not connected",
                                        "Scale battery low", "Temperature unstable", "Time to clean"};
    int shown = 0, seen = 0;
    for (int i = 0; i < static_cast<int>(anita::Warning::Count); i++)
        if (vm.warnings.active(static_cast<anita::Warning>(i)))
            seen++;
    if (seen < 2)
        return;
    warningIndex = (warningIndex + 1) % seen;
    for (int i = 0; i < static_cast<int>(anita::Warning::Count); i++) {
        if (!vm.warnings.active(static_cast<anita::Warning>(i)))
            continue;
        if (shown++ == warningIndex) {
            showMessage(NAMES[i], 2500);
            return;
        }
    }
}

void AnitaUI::showMessage(const char *text, uint32_t ms) {
    anita::copyText(message, text);
    messageUntil = ::millis() + ms;
    rerender = true;
}

// ---- Screen manager ----

void AnitaUI::handleScreenChange() {
    if (screenLoaded && currentScreen == targetScreen && !reloadScreen)
        return;
    reloadScreen = false;
    if (screenLoaded && currentScreen == ScreenId::Brew)
        brewConfirmVisible = false; // leaving the brew screen dismisses the question
    vm.ui.brewConfirmVisible = brewConfirmVisible;
    loadScreen(targetScreen);
    rerender = true;
}

void AnitaUI::loadScreen(ScreenId id) {
    bloom.setSprites(nullptr, 0); // its copies point at the widgets about to be deleted
    if (screen)
        screen->destroy();
    screen.reset();
    if (content != nullptr)
        lv_obj_del(content);
    screenContext.previous = screenLoaded ? currentScreen : ScreenId::Brew;
    const ScreenId was = currentScreen;
    currentScreen = id;
    screenLoaded = true;

    content = anita::theme::box(scr);
    lv_obj_set_size(content, 480, 480);
    lv_obj_add_flag(content, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(content, backgroundCb, LV_EVENT_CLICKED, this);
    lv_obj_move_to_index(content, 1); // above the Bloom, below the arcs and the disc
    disc.set(anita::Disc::Kind::None, anita::Icon::None, nullptr);
    disc.setCenterX(240);
    disc2.set(anita::Disc::Kind::None, anita::Icon::None, nullptr);

    // The flower closes into the bud at Start (450 ms) and back to rest after Done (1.2 s).
    if (id == ScreenId::Status && !bl.shot) {
        bl.tweenFrom = bl.p;
        bl.tweenAt = ::millis();
        bl.tweenMs = 450;
        bl.grams = 0;
        bl.gramsV = 0;
    } else if (was == ScreenId::Status && id != ScreenId::Status && bl.shot) {
        bl.tweenFrom = bl.p;
        bl.tweenAt = ::millis();
        bl.tweenMs = 1200;
    }

    screen = anita::makeScreen(id);
    screen->setContext(&screenContext);
    screen->create(content, vm);
    screen->update(vm);
    bloom.invalidateAll();
    // A new screen takes its discs as they are: the last screen's ▶ must not linger and fade over the new one. The
    // discs still ease within a screen (Stop to Again, the dimmed play turning solid).
    disc.snap();
    disc2.snap();
}

void AnitaUI::gestureCb(lv_event_t *e) {
    auto *ui = static_cast<AnitaUI *>(lv_event_get_user_data(e));
    lv_indev_t *indev = lv_indev_get_act();
    if (indev == nullptr || !ui->screen)
        return;
    lv_indev_wait_release(indev); // a swipe never clicks the control it started on
    if (ui->errors.visible())
        return; // the popup holds the screen until its X
    ui->screen->onSwipe(lv_indev_get_gesture_dir(indev));
}

void AnitaUI::backgroundCb(lv_event_t *e) {
    auto *ui = static_cast<AnitaUI *>(lv_event_get_user_data(e));
    if (ui->screen)
        ui->screen->onBackgroundTap();
}

bool AnitaUI::showErrorScreen() const { return controller->isErrorState() && !controller->isUpdating(); }

// ---- The persistent layers ----

bool AnitaUI::inShot() const { return currentScreen == ScreenId::Status && vm.brew.valid && !vm.brew.isUtility; }

void AnitaUI::animate(unsigned long now) {
    // the Bloom at its own cadence (20 fps easing to 15, 12 after Stop), checked on every loop pass
    if (lastField == 0 || now - lastField >= static_cast<unsigned long>(fieldPeriodMs)) {
        const float fdt = lastField == 0 ? 0.05f : clampf((now - lastField) / 1000.0f, 0, 0.25f);
        lastField = now;
        const uint64_t t0 = nowUs();
        stepBloom(fdt, now);
        statFieldUs += static_cast<uint32_t>(nowUs() - t0);
    }
    if (lastAnim != 0 && now - lastAnim < 30)
        return; // about 30 Hz for the disc, the arcs and the screens' small animations
    const float dt = lastAnim == 0 ? 0.033f : clampf((now - lastAnim) / 1000.0f, 0, 0.25f);
    lastAnim = now;
    // the ready moment: one 600 ms swell of the disc to 108 %
    float swell = 1;
    const unsigned long ra = now - readyAt;
    if (readyAt != 0 && ra < 600 && (currentScreen == ScreenId::Brew))
        swell = 1 + 0.08f * powf(sinf(3.14159265f * ra / 600.0f), 2);
    disc.step(dt, swell);
    disc2.step(dt, 1);
    trackHold(now);
    updateArcs(dt, now);
    if (screen)
        screen->tick(vm, static_cast<uint32_t>(dt * 1000));
}

// Round 13 (prototype holdable): the hold turns the machine off from any screen while it is on, except while a shot or
// a flush runs (Stop is there), on the error and first-run screens and under a popup.
bool AnitaUI::holdable() const {
    if (!anita::heaterOn(vm) || errors.visible())
        return false;
    if (vm.system.state == anita::SystemState::Updating || vm.system.state == anita::SystemState::Autotuning)
        return false;
    switch (currentScreen) {
    case ScreenId::Standby:
    case ScreenId::Error:
    case ScreenId::Welcome:
        return false;
    case ScreenId::Status:
        return !(vm.brew.valid && vm.brew.active);
    default:
        return true;
    }
}

// Hold anywhere to turn off (round 13, prototype holdRing): a press that stays within 16 px for 2 s calls powerOff. From
// 300 ms the ring runs round the rim and the press is taken from LVGL (lv_indev_wait_release), so letting go never clicks
// the control under the finger; a move or an early release cancels.
void AnitaUI::trackHold(unsigned long now) {
    constexpr unsigned long SHOW_MS = 300, HOLD_MS = 2000;
    constexpr int SLOP = 16;
    if (previewActive) {
        holdRing.set(holdK); // the simulator's previews set it by hand
    } else {
        lv_indev_t *indev = nullptr;
        for (lv_indev_t *i = lv_indev_get_next(nullptr); i != nullptr; i = lv_indev_get_next(i))
            if (lv_indev_get_type(i) == LV_INDEV_TYPE_POINTER)
                indev = i;
        const bool pressed = indev != nullptr && indev->proc.state == LV_INDEV_STATE_PRESSED;
        const lv_point_t p = indev != nullptr ? indev->proc.types.pointer.act_point : lv_point_t{0, 0};
        if (pressed && !holdPressed) { // a new press: only one that starts while the machine can be turned off
            holdAt = holdable() ? (now != 0 ? now : 1) : 0;
            holdFrom = p;
            holdClaimed = false;
        }
        holdPressed = pressed;
        if (!pressed || (holdAt != 0 && (abs(p.x - holdFrom.x) > SLOP || abs(p.y - holdFrom.y) > SLOP || !holdable())))
            holdAt = 0;
        holdK = 0;
        if (holdAt != 0) {
            const unsigned long held = now - holdAt;
            if (held >= SHOW_MS && !holdClaimed) {
                holdClaimed = true;
                lv_indev_wait_release(indev);
            }
            holdK = clampf((held - static_cast<float>(SHOW_MS)) / (HOLD_MS - SHOW_MS), 0, 1);
            if (held >= HOLD_MS) {
                holdAt = 0;
                holdK = 0;
                anita::actions::powerOff();
            }
        }
        holdRing.set(holdK);
    }
    if (holdRing.shown() != ringShown) { // the Bloom must not write past the ring on the top layer
        ringShown = holdRing.shown();
        updateBloomBuffer();
    }
}

// The one flower, stepped at the measured cadence (spec v3.5, v3.6): 20 fps easing to 15 as it covers the disc in a
// shot, 12 after Stop; only during a shot (round 12), nothing at all while it is still.
void AnitaUI::stepBloom(float dt, unsigned long now) {
    anita::Bloom::Params prm;
    const bool shot = inShot();
    const bool chart = shot && vm.local.chart;
    const float T = vm.boiler.currentTemp, tg = anita::setTarget(vm);
    float pt = P_REST, alpha = 0, breathT = 0, spinT = 0;
    bool moving = false;
    if (shot) {
        // grams, critically damped toward the 100 ms reading (tau 0.18 s)
        const bool byWeight = vm.brew.volumetric && vm.brew.targetWeight > 0;
        const float goal = byWeight ? vm.brew.currentWeight / vm.brew.targetWeight
                                    : (vm.brew.targetTimeS > 0 ? vm.brew.elapsedMs / 1000.0f / vm.brew.targetTimeS : 0);
        const float w0 = 1 / 0.18f;
        for (float r = dt; r > 1e-6f; r -= 0.02f) {
            const float h = r < 0.02f ? r : 0.02f;
            bl.gramsV += (w0 * w0 * (goal - bl.grams) - 2 * w0 * bl.gramsV) * h;
            bl.grams += bl.gramsV * h;
        }
        pt = clampf(bl.grams, 0, 1);
        alpha = chart ? 0 : 1;
        const bool running = vm.brew.active;
        breathT = running ? 1 - smooth01(0, 0.05f, pt) : 0;
        spinT = running ? TURN : 0;
        moving = true;
    } // outside a shot the Bloom stays away: a calm, solid ground (round 12)
    bl.shot = shot;
    // p: tween (Start, Done to Ready), the shot's value, or a soft follow (tau 0.7 s)
    if (bl.tweenMs != 0) {
        const float k = (now - bl.tweenAt) / static_cast<float>(bl.tweenMs);
        if (k >= 1) {
            bl.tweenMs = 0;
            bl.p = pt;
        } else {
            bl.p = bl.tweenFrom + (pt - bl.tweenFrom) * eio(k);
        }
        moving = true;
    } else if (shot) {
        bl.p = pt;
    } else {
        bl.p += (pt - bl.p) * (1 - expf(-dt / 0.7f));
        if (fabsf(pt - bl.p) > 0.0005f)
            moving = true;
        else
            bl.p = pt;
    }
    if (previewActive)
        bl.p = pt;
    bl.br += (breathT - bl.br) * (previewActive ? 1 : 1 - expf(-dt / 0.8f));
    bl.bt += dt;
    const bool stopped = shot && !vm.brew.active;
    bl.w += (spinT - bl.w) * (previewActive ? 1 : 1 - expf(-dt / (stopped ? 0.4f : 0.8f)));
    if (fabsf(bl.w) < 1e-4f && spinT == 0)
        bl.w = 0;
    bl.rot += bl.w * dt;
    if (bl.br > 0.002f || bl.w != 0)
        moving = true;
    // the ready moment: one swell, +6 % size, sin² over 1.4 s
    float swell = 1;
    const unsigned long ra = now - readyAt;
    if (readyAt != 0 && ra < 1400 && (currentScreen == ScreenId::Brew || currentScreen == ScreenId::Steam)) {
        swell = 1 + 0.06f * powf(sinf(3.14159265f * ra / 1400.0f), 2);
        moving = true;
    }
    prm.p = bl.p;
    prm.rot = bl.rot;
    prm.breath = bl.br * (0.5f - 0.5f * cosf(2 * 3.14159265f * bl.bt / BREATH_T));
    prm.swell = swell;
    prm.alpha = alpha;
    prm.fill = shot ? 0.10f : 0.06f;
    prm.shotScrims = shot;
    prm.dim = currentScreen == ScreenId::Standby && !awake ? 1.0f // the always-on clock: black, only time and date
              : currentScreen == ScreenId::Brew && vm.local.resting ? 0.35f
                                                                    : 0;
    if (bloom.visible() || alpha > 0)
        protectOverlays();
    bloom.update(prm);
    statFrames += bloom.stats().full || bloom.stats().deltaPx > 0 || bloom.stats().invalidated > 0 ? 1 : 0;
    // cadence: 20 fps, easing to 15 as the flower covers the disc, 12 after Stop; idle when still
    float fps = 20;
    if (shot)
        fps = stopped ? 12 : 20 - 5 * smooth01(0.25f, 0.7f, bl.p);
    fieldPeriodMs = moving ? 1000.0f / fps : 100.0f;
}

// Everything drawn above the field: the words and the disc are composited by the delta path itself (sprites, as
// measured in the bench); every other widget is protected (LVGL redraws it where the petals move under it).
namespace {
uint32_t labelSig(lv_obj_t *o, const lv_area_t &a) {
    uint32_t h = 2166136261u;
    for (const char *t = lv_label_get_text(o); t && *t; t++)
        h = (h ^ static_cast<uint8_t>(*t)) * 16777619u;
    h ^= lv_color_to32(lv_obj_get_style_text_color(o, LV_PART_MAIN)) * 31u;
    h ^= static_cast<uint32_t>(lv_obj_get_style_text_opa(o, LV_PART_MAIN)) << 24;
    h = (h ^ static_cast<uint32_t>(a.x1 * 7919 + a.y1 * 104729 + a.x2 * 31 + a.y2)) * 16777619u;
    return h;
}
} // namespace

void AnitaUI::protectOverlays() {
    lv_area_t areas[64];
    anita::Bloom::SpriteRef sprites[16];
    int n = 0, ns = 0;
    struct Walk {
        static void visit(lv_obj_t *o, lv_area_t *areas, int &n, anita::Bloom::SpriteRef *sprites, int &ns) {
            const uint32_t count = lv_obj_get_child_cnt(o);
            for (uint32_t i = 0; i < count && n < 64; i++) {
                lv_obj_t *c = lv_obj_get_child(o, i);
                if (lv_obj_has_flag(c, LV_OBJ_FLAG_HIDDEN))
                    continue;
                if (lv_obj_get_child_cnt(c) > 0) {
                    visit(c, areas, n, sprites, ns);
                    continue;
                }
                if (anita::theme::isHitArea(c) && !lv_obj_has_state(c, LV_STATE_PRESSED))
                    continue;
                lv_area_t a;
                lv_obj_get_coords(c, &a);
                if (lv_obj_check_type(c, &lv_label_class) && ns < 14) {
                    sprites[ns++] = {c, labelSig(c, a)};
                    continue;
                }
                const lv_coord_t ext = _lv_obj_get_ext_draw_size(c) + 1;
                lv_area_increase(&a, ext, ext);
                areas[n++] = a;
            }
        }
    };
    if (content != nullptr) {
        lv_obj_update_layout(content);
        Walk::visit(content, areas, n, sprites, ns);
    }
    if (disc.shown())
        sprites[ns++] = {disc.obj(), disc.version()};
    if (disc2.shown() && ns < 16)
        sprites[ns++] = {disc2.obj(), disc2.version()};
    bloom.setProtected(areas, n);
    bloom.setSprites(sprites, ns);
}

void AnitaUI::updateArcs(float dt, unsigned long now) {
    anita::EdgeArcs::State s;
    const ScreenId sc = currentScreen;
    // the runaway error with a believable reading is "too hot"; without one it is the sensor (as ErrorScreen)
    const bool runaway = sc == ScreenId::Error && vm.boiler.tempSensorFault;
    const bool hot = runaway && vm.boiler.currentTemp > 0 && vm.boiler.currentTemp < 250;
    const bool sensor = runaway && !hot;
    const float hiT = hot || vm.system.mode == MODE_STEAM ? 170.0f : 140.0f;
    arcHi += (hiT - arcHi) * (previewActive ? 1 : 1 - expf(-dt / 0.35f));
    if (fabsf(arcHi - hiT) < 0.05f)
        arcHi = hiT;
    if (sc == ScreenId::Error)
        s.left = hot || sensor;
    else
        s.left = anita::heaterOn(vm) && sc != ScreenId::Standby && sc != ScreenId::Welcome;
    s.temp = vm.boiler.currentTemp;
    s.hi = arcHi;
    s.setpoint = sc == ScreenId::Error ? NAN : anita::setTarget(vm);
    s.fault = sensor;
    // honey while the boiler travels; on arrival the honey melts into cream over 900 ms
    const bool travelling = anita::heaterOn(vm) && (anita::warming(vm) || anita::cooling(vm)) && sc != ScreenId::Status;
    const float meltT = travelling || vm.boiler.currentTemp > 150 || hot ? 0 : 1;
    arcMelt += (meltT - arcMelt) * (previewActive || meltT == 0 ? 1 : 1 - expf(-dt / 0.3f));
    s.melt = arcMelt;
    if (inShot()) {
        s.right = true;
        s.grams = vm.brew.volumetric ? vm.brew.currentWeight
                                     : (vm.brew.targetTimeS > 0 ? vm.brew.elapsedMs / 1000.0f / vm.brew.targetTimeS * vm.brew.targetWeight
                                                                : 0);
        s.yield = vm.brew.targetWeight > 0 ? vm.brew.targetWeight : vm.selected.targetWeight;
        s.estimated = !vm.brew.volumetric;
        if (s.yield <= 0) {
            s.yield = 36;
            s.right = false;
        }
    }
    s.opa = sc == ScreenId::Brew && vm.local.resting ? 0.5f : 1;
    s.opa *= std::max(0.0f, 1 - holdK / 0.15f); // the hold ring takes the rim: the arcs step aside in its first 15 %
    (void)now;
    arcs.update(s);
}

// ---- Moments: the ready moment, the end of a shot, the last shot, resting, the woken clock ----

void AnitaUI::trackMoments(unsigned long now) {
    const bool off = !anita::readyNow(vm);
    if (wasOffTarget && !off && anita::heaterOn(vm))
        readyAt = now;
    wasOffTarget = off;
    if (!anita::warming(vm))
        dipFrom = NAN;
    // the end of a shot
    const bool active = vm.brew.valid && vm.brew.active;
    if (startedThisFrame) { // a shot started since the last render: vm.brew is already the new one
        startedThisFrame = false;
        wasBrewActive = true;
        doneAt = 0;
        firstDropMs = 0;
        tareSeen = false;
    }
    // the first drops: the grind is judged from here (core/GrindAdvisor.h), not from the profile's preinfusion
    // only after the scale read ~0: the first readings can still be the cup before the start's tare (shot #9 read 51.5 g
    // at 0.1 s and was judged from there: "Slow, coarser" for a good shot)
    if (active && vm.brew.currentWeight < TARE_SEEN_G)
        tareSeen = true;
    if (active && tareSeen && !vm.brew.isUtility && vm.brew.volumetric && firstDropMs == 0 && vm.brew.currentWeight >= 1.0f)
        firstDropMs = std::max<uint32_t>(1, vm.brew.elapsedMs);
    if (wasBrewActive && !active) {
        doneAt = now;
        lastProcessUtility = vm.brew.isUtility;
        if (!vm.brew.isUtility) {
            if (anita::warming(vm))
                dipFrom = vm.boiler.currentTemp;
            const float t = vm.brew.elapsedMs / 1000.0f, w = vm.brew.currentWeight;
            if (w >= 3 || (!vm.brew.volumetric && t >= 3)) {
                lastValid = true;
                lastTimeS = t;
                lastWeight = w;
                lastDripS = firstDropMs > 0 && vm.brew.elapsedMs > firstDropMs ? (vm.brew.elapsedMs - firstDropMs) / 1000.0f : 0;
                const float T = anita::judgedTimeS(vm);
                lastZone = lastDripS > 0 ? grind::zone(lastDripS) : (t < 0.85f * T ? 0 : (t <= 1.1f * T ? 1 : 2));
                if (vm.brew.endedOnWeight && lastDripS > 0) { // the grind advice Done shows (StatusScreen)
                    char tip[40];
                    grind::text(grind::advise(lastDripS), tip, sizeof tip);
                    eventLog.info("grind: %.1f s, %.1f s from the first drops, %s", static_cast<double>(t),
                                  static_cast<double>(lastDripS), tip);
                }
            }
        }
    }
    if (active)
        lastProcessUtility = vm.brew.isUtility;
    wasBrewActive = active;
    // the woken clock falls back asleep after 8 s untouched
    if (currentScreen == ScreenId::Standby && awake && lv_disp_get_inactive_time(nullptr) > AWAKE_MS) {
        awake = false;
        rerender = true;
    }
    if (currentScreen != ScreenId::Standby)
        awake = true;
}

void AnitaUI::fillLocal(ViewModel &out, unsigned long now) {
    anita::LocalVM &l = out.local;
    anita::copyText(l.message, messageUntil != 0 ? message : "");
    l.lastValid = lastValid;
    l.lastTimeS = lastTimeS;
    l.lastWeight = lastWeight;
    l.lastZone = lastZone;
    l.lastDripS = lastDripS;
    l.resting = currentScreen == ScreenId::Brew && anita::readyNow(out) && brewMode == anita::BrewMode::Ready &&
                lv_disp_get_inactive_time(nullptr) > REST_MS;
    l.awake = awake;
    l.readyAgeMs = readyAt == 0 ? 100000 : static_cast<uint32_t>(std::min<unsigned long>(now - readyAt, 100000));
    l.doneAgeMs = doneAt == 0 ? 100000 : static_cast<uint32_t>(std::min<unsigned long>(now - doneAt, 100000));
    l.dipFrom = dipFrom;
    l.scaleSearching = !out.system.scaleConnected && scaleSearchUntil != 0 && now < scaleSearchUntil;
    l.wifiSearching = !out.system.wifi && wifiSearchUntil != 0 && now < wifiSearchUntil;
    const uint8_t battery = BLEScales.getBatteryLevel();
    l.scaleBattery = battery <= 100 ? static_cast<int8_t>(battery) : -1;
    l.adjustField = adjustField_;
    if (currentScreen != ScreenId::Status)
        chart = false;
    l.chart = chart;
    // the line shows "0.0 g" for 1.4 s after a tare
    if (tareAt != 0 && now - tareAt < 1400) {
        out.scale.weight = 0;
        l.tareFlash = true;
    } else {
        l.tareFlash = false;
    }
}

// ---- ViewModel ----

void AnitaUI::fillViewModel(ViewModel &out) {
    mode = controller->getMode();
    const SystemInfo info = controller->getSystemInfo(); // one copy per render (it holds Strings)
    fillSystem(out, info);
    fillWarnings(out);
    fillUi(out, info);
    fillBoiler(out, info.capabilities.dualBoiler);
    fillProfiles(out);
    fillBrew(out);

    const auto dosing = SmartDose.getUIState();
    out.scale.weight = static_cast<float>(currentScreen == ScreenId::Brew && dosing.state != 0 ? dosing.weight : activeWeight);
    out.scale.doseState = dosing.state;
    out.scale.doseAvailable = dosing.available;
    out.scale.doseWaiting = dosing.blinking;

    const ::Settings &settings = controller->getSettings();
    out.grind.targetWeight = static_cast<float>(settings.getTargetGrindVolume());
    out.grind.targetTimeMs = settings.getTargetGrindDuration();
}

void AnitaUI::fillSystem(ViewModel &out, const SystemInfo &info) {
    anita::SystemVM &s = out.system;
    const ::Settings &settings = controller->getSettings();
    const SystemState state = controller->getSystemState();
    s.state = static_cast<anita::SystemState>(state);
    s.errorCode = controller->getError();
    anita::copyText(s.errorLabel, state != SYSTEM_READY ? controller->getSystemStateMessage().c_str() : "");
    s.mode = mode;
    s.controllerConnected = controller->getClientController()->isConnected();
    s.wifi = !apActive && WiFi.status() == WL_CONNECTED;
    s.apActive = apActive;
    s.updateAvailable = updateAvailable;
    s.otaProgress = otaProgress;
    s.dualBoiler = info.capabilities.dualBoiler;
    s.pressureAvailable = info.capabilities.pressure;
    s.grindAvailable = settings.isSmartGrindActive() || (!s.dualBoiler && settings.getAltRelayFunction() == ALT_RELAY_GRIND);
    s.volumetricAvailable = controller->isVolumetricAvailable();
    s.scaleConnected = controller->isBluetoothScaleHealthy() || controller->isHardwareScaleHealthy();
    const auto dosing = SmartDose.getUIState();
    s.scaleAvailable = (currentScreen == ScreenId::Brew && dosing.state != 0) ||
                       controller->isScaleSourceHealthy(controller->getEffectiveScaleSource());
    s.setupDone = settings.isSetupDone();
    s.clock24h = settings.isClock24hFormat();
    s.rotated = settings.isDisplayRotated();
    s.brightness = settings.getMainBrightness();
    s.alwaysOn = settings.getStandbyBrightness() > 0;
    s.standbyTimeoutMs = settings.getStandbyTimeout();

    char timeBuf[8] = "";
    char suffix[4] = "";
    char dateBuf[16] = "";
    // Not getLocalTime(): without a set clock (AP mode, before NTP) it delay()s 10 ms on every render.
    struct tm timeinfo;
    const time_t now = time(nullptr);
    localtime_r(&now, &timeinfo);
    if (timeinfo.tm_year > 2016 - 1900) {
        strftime(timeBuf, sizeof(timeBuf), s.clock24h ? "%H:%M" : "%I:%M", &timeinfo);
        if (!s.clock24h)
            strftime(suffix, sizeof(suffix), "%p", &timeinfo);
        static const char *const DAYS[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
        static const char *const MONTHS[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
        snprintf(dateBuf, sizeof dateBuf, "%s %d %s", DAYS[timeinfo.tm_wday % 7], timeinfo.tm_mday, MONTHS[timeinfo.tm_mon % 12]);
    }
    // No leading zero: "7:42".
    anita::copyText(s.time, timeBuf[0] == '0' ? timeBuf + 1 : timeBuf);
    anita::copyText(s.timeSuffix, suffix);
    anita::copyText(s.date, dateBuf);

    if (s.wifi != lastWifi) {
        lastWifi = s.wifi;
        networkDirty = true;
    }
    if (networkDirty.exchange(false))
        fillNetwork(s);
    anita::copyText(s.displayVersion, BUILD_GIT_VERSION);
    anita::copyText(s.controllerVersion, info.version.c_str());
}

// IP, network name, hostname and the access QR: Strings built only after a Wi-Fi or settings change.
void AnitaUI::fillNetwork(anita::SystemVM &s) {
    const ::Settings &settings = controller->getSettings();
    const String ip = apActive ? String("4.4.4.1") : WiFi.localIP().toString();
    anita::copyText(s.ip, ip.c_str());
    const String network = apActive ? String("AnitaMate") : s.wifi ? settings.getWifiSsid() : String("Disconnected");
    anita::copyText(s.network, network.c_str());
    const String host = settings.getMdnsName() + ".local";
    anita::copyText(s.hostname, host.c_str());
    anita::copyText(s.qrContent, accessQrContent().c_str());
}

// AP mode: join-network QR (the captive portal opens the web UI); on Wi-Fi: the device URL.
String AnitaUI::accessQrContent() const {
    if (apActive) {
        // WIFI: QR syntax; escape \ ; , : " in the password per the spec.
        const String pw = controller->getSettings().getWifiApPassword();
        String escaped;
        escaped.reserve(pw.length() + 4);
        for (size_t i = 0; i < pw.length(); i++) {
            const char c = pw.charAt(i);
            if (c == '\\' || c == ';' || c == ',' || c == ':' || c == '"')
                escaped += '\\';
            escaped += c;
        }
        return escaped.isEmpty() ? String("WIFI:S:AnitaMate;;;;") : "WIFI:S:AnitaMate;T:WPA;P:" + escaped + ";;";
    }
    if (WiFi.status() == WL_CONNECTED)
        return "http://" + WiFi.localIP().toString() + "/";
    return String();
}

void AnitaUI::fillWarnings(ViewModel &out) {
    const WarningManager &wm = controller->getWarnings();
    anita::WarningsVM &w = out.warnings;
    auto set = [&w](anita::Warning type, bool warn, bool error) {
        w.warn[static_cast<int>(type)] = warn;
        w.error[static_cast<int>(type)] = error;
    };
    set(anita::Warning::Water, wm.isWarn(WARNING_WATER), wm.isError(WARNING_WATER));
    set(anita::Warning::Flush, wm.isWarn(WARNING_FLUSH), wm.isError(WARNING_FLUSH));
    set(anita::Warning::Switch, wm.isWarn(WARNING_SWITCH), wm.isError(WARNING_SWITCH));
    set(anita::Warning::ScaleConnected, wm.isWarn(WARNING_SCALE_CONNECTED), wm.isError(WARNING_SCALE_CONNECTED));
    set(anita::Warning::ScaleBattery, wm.isWarn(WARNING_SCALE_BATTERY), wm.isError(WARNING_SCALE_BATTERY));
    set(anita::Warning::Temperature, wm.isWarn(WARNING_TEMPERATURE), wm.isError(WARNING_TEMPERATURE));
    set(anita::Warning::Clean, wm.isWarn(WARNING_BACKFLUSH) || wm.isWarn(WARNING_DESCALING),
        wm.isError(WARNING_BACKFLUSH) || wm.isError(WARNING_DESCALING));
}

void AnitaUI::fillUi(ViewModel &out, const SystemInfo &info) {
    const ::Settings &settings = controller->getSettings();
    anita::UiVM &u = out.ui;
    const bool dual = info.capabilities.dualBoiler;
    u.brewAdjust = brewMode == anita::BrewMode::Adjust;
    u.brewConfirmVisible = brewConfirmVisible;
    u.active = dual && currentScreen == ScreenId::Steam   ? controller->isSteamHeaterActive()
               : dual && currentScreen == ScreenId::Water ? controller->isWaterValveActive()
                                                          : controller->isActive();
    u.steamActive = dual && controller->isSteamHeaterActive();
    u.grindActive = controller->isGrindActive();
    u.grindVolumetric = controller->isVolumetricAvailable() && settings.isVolumetricTarget();
    u.brewVolumetric = u.grindVolumetric;
    u.chartMode = info.capabilities.pressure;
    {
        std::lock_guard<std::mutex> guard(profilesMutex);
        const int n = static_cast<int>(favoritedProfileIds.size());
        u.hasPrevProfile = n > 1;
        u.hasNextProfile = n > 1;
    }
}

void AnitaUI::fillBoiler(ViewModel &out, bool dual) {
    anita::BoilerVM &b = out.boiler;
    const bool showSteamTemp = dual && currentScreen == ScreenId::Steam;
    b.currentTemp = showSteamTemp ? controller->getCurrentSteamTemp() : controller->getCurrentTemp();
    b.targetTemp = showSteamTemp ? controller->getTargetSteamTemp() : controller->getTargetTemp();
    b.currentPressure = controller->getCurrentPressure();
    b.targetPressure = controller->getTargetPressure();
    b.currentFlow = controller->getCurrentPumpFlow();
    b.temperatureStable = controller->getWarnings().isTemperatureStable();
    b.tempSensorFault = controller->isErrorState() && controller->getError() == ERROR_CODE_RUNAWAY;
    b.pressureSensorFault = false;
    out.steamTarget = dual ? controller->getTargetSteamTemp() : controller->getTargetTemp();
    out.waterTarget = controller->getTargetTemp();
}

void AnitaUI::fillProfiles(ViewModel &out) {
    if (!initialized || profileManager == nullptr)
        return;
    const Profile &selected = profileManager->getSelectedProfile();
    anita::fillProfile(out.selected, selected);
    out.selected.dirty = profileDirty;
    bool populated = false;
    {
        std::lock_guard<std::mutex> guard(profilesMutex);
        const int count = static_cast<int>(favoritedProfiles.size());
        if (count > 0 && currentProfileIdx >= 0 && currentProfileIdx < count) {
            anita::fillProfile(out.preview, favoritedProfiles[currentProfileIdx]);
            populated = true;
        }
    }
    if (!populated) {
        out.preview = out.selected;
        out.preview.dirty = false;
    }
}

// Mirror the live BrewProcess.
void AnitaUI::fillBrew(ViewModel &out) {
    if (!initialized)
        return;
    anita::BrewVM &b = out.brew;
    b.shotMaxPressure = shots.maxPressure();
    b.shotAvgFlow = shots.avgFlow();

    // Hold the process lock across every deref below; the logic/AsyncTCP/BLE tasks delete the process at any time.
    std::lock_guard<std::recursive_mutex> guard(controller->getProcessLock());
    Process *process = controller->getProcess();
    if (process == nullptr)
        process = controller->getLastProcess();
    if (process == nullptr || process->getType() != MODE_BREW) {
        b.valid = false;
        b.active = false;
        b.complete = false;
        b.phaseName[0] = '\0';
        b.elapsedMs = 0;
        b.progress = 0.0f;
        b.currentWeight = 0.0f;
        return;
    }
    auto *bp = static_cast<BrewProcess *>(process);
    if (bp->profile.phases.empty() || bp->phaseIndex >= bp->profile.phases.size())
        return; // mid-mutation: keep the last values

    const Phase &phase = bp->currentPhase;
    const bool active = process->isActive();
    b.valid = true;
    b.active = active;
    b.complete = process->isComplete();
    b.endedOnWeight = !active && bp->processPhase == ProcessPhase::FINISHED &&
                      (bp->lastExitReason == PhaseExitReason::TARGET_VOLUMETRIC ||
                       bp->lastExitReason == PhaseExitReason::TARGET_RATIO);
    b.isUtility = bp->profile.utility;
    b.phaseIsBrew = phase.phase == PhaseType::PHASE_TYPE_BREW;
    b.phaseIndex = static_cast<int>(bp->phaseIndex);
    b.phaseCount = static_cast<int>(bp->profile.phases.size());
    b.phaseTargetPressure = phase.pumpIsSimple ? 0.0f : std::max(0.0f, phase.pumpAdvanced.pressure);
    if (active)
        anita::copyText(b.phaseName, phase.name.c_str());
    else
        anita::copyText(b.phaseName, "Finished");

    unsigned long now = ::millis();
    if (!active && bp->finished > 0)
        now = bp->finished;
    b.elapsedMs = (bp->processStarted > 0 && now >= bp->processStarted) ? now - bp->processStarted : 0;
    b.volumetric = bp->target == ProcessTarget::VOLUMETRIC;
    b.currentWeight = static_cast<float>(bp->currentVolume);
    b.targetWeight = static_cast<float>(bp->getBrewVolume());
    b.targetTimeS = bp->getTotalDuration() / 1000.0f;
    b.dose = bp->profile.dose;
    b.temperature = bp->getTemperature();
    if (b.volumetric && b.targetWeight > 0.0f)
        b.progress = std::min(1.0f, b.currentWeight / b.targetWeight);
    else
        b.progress = b.targetTimeS > 0.0f ? std::min(1.0f, b.elapsedMs / 1000.0f / b.targetTimeS) : 0.0f;
    b.phaseStartFraction = -1.0f;
}

// Samples the running shot every 250 ms for the chart.
void AnitaUI::updateShotRecorder() {
    std::lock_guard<std::recursive_mutex> guard(controller->getProcessLock());
    Process *process = controller->getProcess();
    if (process == nullptr || process->getType() != MODE_BREW || !process->isActive())
        return;
    auto *bp = static_cast<BrewProcess *>(process);
    const bool volumetric = controller->isVolumetricAvailable();
    if (bp->processStarted != shots.processStarted) {
        shots.reset(bp->getTotalDuration() / 1000.0f, volumetric ? static_cast<float>(bp->getBrewVolume()) : 0.0f);
        shots.processStarted = bp->processStarted;
        shots.phaseIndex = bp->phaseIndex;
    }
    if (bp->phaseIndex != shots.phaseIndex) {
        shots.phaseIndex = bp->phaseIndex;
        shots.phasePending = true;
    }
    const unsigned long now = ::millis();
    if (shots.lastSample != 0 && now - shots.lastSample < anita::ShotRecorder::INTERVAL_MS)
        return;
    const bool behind = shots.lastSample == 0 || now - shots.lastSample >= 2 * anita::ShotRecorder::INTERVAL_MS;
    shots.lastSample = behind ? now : shots.lastSample + anita::ShotRecorder::INTERVAL_MS;
    shots.add(controller->getCurrentPressure(), controller->getCurrentPumpFlow(),
              volumetric ? static_cast<float>(bp->currentVolume) : NAN, shots.phasePending);
    shots.phasePending = false;
}

// One line every 10 s: field cadence, core 1 busy time, heap.
void AnitaUI::logStats(unsigned long now) {
    if (statsAt == 0) {
        statsAt = now;
        return;
    }
#ifdef ANITA_BLOOM_DEMO
    constexpr unsigned long STATS_MS = 3000;
#else
    constexpr unsigned long STATS_MS = 10000;
#endif
    if (now - statsAt < STATS_MS)
        return;
    const float s = (now - statsAt) / 1000.0f;
#if defined(ESP_PLATFORM) && !defined(GAGGIMATE_SIM)
    ESP_LOGI("AnitaUI", "screen %s %s fps %.1f busy %d%% (lvgl %d%%, %u kpx/s) field %.1f ms heap int %u (min %u, largest %u) psram %u",
             anita::screenName(currentScreen), directFb ? "direct" : "buffered", statFrames / s, static_cast<int>(statBusyUs / 10000.0f / s),
             static_cast<int>(statLvglUs / 10000.0f / s), static_cast<unsigned>(g_renderedPx / 1000 / s),
             statFrames ? statFieldUs / 1000.0f / statFrames : 0.0f,
             static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_INTERNAL)),
             static_cast<unsigned>(heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL)),
             static_cast<unsigned>(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL)),
             static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_SPIRAM)));
#else
    (void)s;
#endif
    statsAt = now;
    statFrames = 0;
    statFieldUs = 0;
    statBusyUs = 0;
    statLvglUs = 0;
    g_renderedPx = 0;
}

#ifdef ANITA_BLOOM_DEMO
// env:display-bloom-demo: a 66 s loop that drives the screens with made-up data (the machine is never told anything):
// 0-20 s the brew screen heating 60 to 93, 20-26 s ready, 26-60 s a 36 g shot (stop at 29.3 s), 60-66 s Done.
void AnitaUI::demo(unsigned long now) {
    const float t = fmodf(now / 1000.0f, 66.0f);
    vm.system.mode = MODE_BREW;
    vm.system.state = anita::SystemState::Ready;
    vm.boiler.targetTemp = 93;
    vm.selected.valid = true;
    anita::copyText(vm.selected.name, "Classic espresso");
    vm.selected.targetWeight = 36;
    vm.selected.volumetric = true;
    vm.selected.durationS = 30;
    if (t < 26) {
        vm.boiler.currentTemp = t < 20 ? 60 + 33 * t / 20 : 93;
        vm.brew.valid = false;
        if (targetScreen != ScreenId::Brew)
            changeScreen(ScreenId::Brew);
        return;
    }
    const float s = t - 26, stop = 29.3f;
    const float shot = s < stop ? s : stop;
    vm.brew.valid = true;
    vm.brew.isUtility = false;
    vm.brew.active = s < stop;
    vm.brew.volumetric = true;
    vm.brew.targetWeight = 36;
    vm.brew.targetTimeS = 30;
    vm.brew.elapsedMs = static_cast<uint32_t>(shot * 1000);
    vm.brew.currentWeight = shot < 6.5f ? 0 : 36 * powf((shot - 6.5f) / (stop - 6.5f), 1.1f);
    anita::copyText(vm.brew.phaseName, shot < 8 ? "Preinfusion" : "Extraction");
    vm.boiler.currentTemp = 93 - 6 * vm.brew.currentWeight / 36;
    if (!vm.brew.active && doneAt < now - static_cast<unsigned long>((s - stop) * 1000) - 200)
        doneAt = now - static_cast<unsigned long>((s - stop) * 1000);
    vm.local.doneAgeMs = vm.brew.active ? 100000 : static_cast<uint32_t>((s - stop) * 1000);
    if (targetScreen != ScreenId::Status)
        changeScreen(ScreenId::Status);
}
#endif

#ifdef GAGGIMATE_SIM
void AnitaUI::setPreview(ScreenId target, const ViewModel &preview) {
    previewActive = false;
    welcomeActive = false;
    targetScreen = target;
    vm = preview;
    brewMode = preview.ui.brewAdjust ? anita::BrewMode::Adjust : anita::BrewMode::Ready;
    brewConfirmVisible = preview.ui.brewConfirmVisible;
    awake = preview.local.awake;
    adjustField_ = preview.local.adjustField;
    readyAt = preview.local.readyAgeMs >= 100000 ? 0 : ::millis() - preview.local.readyAgeMs;
    dipFrom = preview.local.dipFrom;
    holdK = preview.local.holdK;
    previewActive = true;
    rerender = true;
    lv_anim_del_all();
    if (target == ScreenId::Status) {
        bl.shot = true; // no Start tween in a screenshot
        const bool byWeight = vm.brew.volumetric && vm.brew.targetWeight > 0;
        bl.grams = byWeight ? vm.brew.currentWeight / vm.brew.targetWeight
                            : (vm.brew.targetTimeS > 0 ? vm.brew.elapsedMs / 1000.0f / vm.brew.targetTimeS : 0);
        bl.gramsV = 0;
        bl.rot = TURN * vm.brew.elapsedMs / 1000.0f;
    }
    handleScreenChange();
    if (screen)
        screen->update(vm);
    disc.snap();
    disc2.snap();
    bl.tweenMs = 0;
    stepBloom(0.05f, ::millis());
    updateArcs(1, ::millis());
}
#endif

void AnitaUI::loopTask(void *arg) {
    auto *ui = static_cast<AnitaUI *>(arg);
    while (true) {
        ui->loop();
        vTaskDelay(10 / portTICK_PERIOD_MS);
    }
}

void AnitaUI::profileLoopTask(void *arg) {
    auto *ui = static_cast<AnitaUI *>(arg);
    while (true) {
        ui->loopProfiles();
        vTaskDelay(25 / portTICK_PERIOD_MS);
    }
}
