#include "AnitaUI.h"

#include "Actions.h"
#include "theme.h"
#include <WiFi.h>
#include <algorithm>
#include <cmath>
#include <display/core/Controller.h>
#include <display/core/ProfileImage.h>
#include <display/core/process/BrewProcess.h>
#include <display/core/process/Process.h>
#include <display/plugins/SmartDosePlugin.h>
#include <esp32-hal-psram.h>
#include <utility>
#include <version.h>
#ifdef ANITA_ANIM_BENCH
#include "bench/AnimBench.h"
#endif

using anita::ScreenId;
using anita::SideScale;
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

constexpr unsigned long HEAT_ETA_WINDOW_MS = 15000; // heating rate measured over 15 s
constexpr float HEAT_ETA_MIN_RATE = 0.02f;          // degC/s; slower counts as "unknown"

// True while any pointer input device (the touch panel) is pressed.
bool pointerPressed() {
    for (lv_indev_t *indev = lv_indev_get_next(nullptr); indev != nullptr; indev = lv_indev_get_next(indev)) {
        if (lv_indev_get_type(indev) == LV_INDEV_TYPE_POINTER && indev->proc.state == LV_INDEV_STATE_PRESSED)
            return true;
    }
    return false;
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
    pluginManager->on("boiler:currentTemperature:change", [=](Event const &event) {
        const int newTemp = static_cast<int>(event.getFloat("value"));
        if (newTemp != currentTemp) {
            currentTemp = newTemp;
            rerender = true;
        }
    });
    pluginManager->on("boiler:pressure:change", [=](Event const &event) {
        const float newPressure = event.getFloat("value");
        if (round(newPressure * 10.0f) != round(pressure * 10.0f)) {
            pressure = newPressure;
            rerender = true;
        }
    });
    pluginManager->on("boiler:targetTemperature:change", [=](Event const &event) {
        const int newTemp = static_cast<int>(event.getFloat("value"));
        if (newTemp != targetTemp) {
            targetTemp = newTemp;
            rerender = true;
        }
    });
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
        mode = event.getInt("value");
        if (mode >= MODE_STANDBY && mode <= MODE_GRIND)
            changeScreen(screenForMode(mode));
    });
    pluginManager->on("settings:changed", [this](Event const &) {
        networkDirty = true; // hostname, SSID or AP password may have changed
        rerender = true;     // e.g. stop by weight / by time changed from the web
        if (welcomeActive && controller->getSettings().isSetupDone())
            onWelcomeContinue();
    });
    pluginManager->on("controller:brew:start", [this](Event const &) { changeScreen(ScreenId::Status); });
    pluginManager->on("controller:brew:clear", [this](Event const &) {
        // Also when the Status screen is only requested: a start and clear inside one render (a switch
        // flicked on and off) must not leave the panel on an empty Status screen.
        if (currentScreen == ScreenId::Status || targetScreen == ScreenId::Status)
            changeScreen(ScreenId::Brew);
    });
    pluginManager->on("controller:bluetooth:waiting", triggerRender);
    pluginManager->on("controller:brew:confirm", [this](Event const &) {
        if (currentScreen != ScreenId::Brew)
            changeScreen(ScreenId::Brew);
        setBrewConfirmVisible(true);
    });
    // Answered elsewhere (web UI, other client): drop the overlay.
    pluginManager->on("controller:brew:confirm:cancel", [this](Event const &) { setBrewConfirmVisible(false); });
    pluginManager->on("controller:brew:start", [this](Event const &) { setBrewConfirmVisible(false); });
    pluginManager->on("controller:bluetooth:connect", [this](Event const &) {
        if (currentScreen == ScreenId::Standby && !controller->getSystemInfo().protocolMismatch && !initialized) {
            const ::Settings &settings = controller->getSettings();
            if (settings.getStartupMode() == MODE_BREW)
                changeScreen(ScreenId::Brew);
            else
                standbyEnterTime = ::millis();
        }
        initialized = true;
        rerender = true;
    });
    pluginManager->on("controller:bluetooth:disconnect", triggerRender);
    pluginManager->on("controller:wifi:connect", [this](Event const &event) {
        apActive = event.getInt("AP");
        networkDirty = true;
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
    // Called for every downloaded chunk: re-render only when the shown percentage changes.
    pluginManager->on("ota:update:progress", [this](Event const &event) {
        const int progress = event.getInt("progress");
        if (progress != otaProgress) {
            otaProgress = progress;
            rerender = true;
        }
    });
    // Each component (display firmware, file system, controller) counts from 0 to 100 again.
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
    pluginManager->on("controller:error", [this](Event const &) {
        rerender = true;
        changeScreen(showErrorScreen() ? ScreenId::Error : ScreenId::Standby);
    });
    // Incompatible firmware on the other end: control is inhibited (OTA only); Standby shows it.
    pluginManager->on("controller:protocol:mismatch", [this](Event const &) {
        rerender = true;
        changeScreen(ScreenId::Standby);
    });
    pluginManager->on("controller:autotune:start", [this](Event const &) { changeScreen(ScreenId::Standby); });
    pluginManager->on("controller:autotune:result", [this](Event const &) { changeScreen(ScreenId::Standby); });

    pluginManager->on("profiles:profile:select", [this](Event const &) {
        reloadProfiles();
        rerender = true;
    });
    pluginManager->on("profiles:profile:favorite", [this](Event const &) { reloadProfiles(); });
    pluginManager->on("profiles:profile:unfavorite", [this](Event const &) { reloadProfiles(); });
    pluginManager->on("profiles:profile:save", [this](Event const &) { reloadProfiles(); });
    pluginManager->on("profiles:image:change", [this](Event const &) {
        imageGeneration++;
        reloadProfiles();
        rerender = true;
    });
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
    {
        Preferences prefs;
        prefs.begin(PREFS_NAMESPACE, true);
        swipeHintsShown = prefs.getInt(PREFS_SWIPE_HINTS, 0);
        prefs.end();
    }
    anita::theme::init();
    arcs.create(lv_layer_top());
    screenContext.shots = &shots;
    // First run boots straight into the welcome screen; it stays until the setup wizard finishes or is skipped.
    welcomeActive = !controller->getSettings().isSetupDone();
    targetScreen = welcomeActive ? ScreenId::Welcome : ScreenId::Standby;
    fillViewModel(vm);
    handleScreenChange();
    applyArcs();
    arcs.snap();
    lv_task_handler();
    delay(100);
    setBrightness(controller->getSettings().getMainBrightness());
}

void AnitaUI::loop() {
    const unsigned long now = ::millis();
    const unsigned long diff = now - lastRender;

    if (touchFlushHeld) {
        if (!controller->isActive()) {
            touchFlushHeld = false;
        } else if (!pointerPressed()) {
            touchFlushHeld = false;
            controller->onFlushRelease();
        }
    }

    if ((controller->isActive() && diff > anita::RERENDER_INTERVAL_ACTIVE) || diff > anita::RERENDER_INTERVAL_IDLE)
        rerender = true;

    if (rerender) {
        rerender = false;
        lastRender = now;
        if (!previewActive) {
            // Not during an OTA: Standby shows its progress, and Restart on the Error screen would abort it.
            if (showErrorScreen())
                changeScreen(ScreenId::Error);
            fillViewModel(vm);
            updateShotRecorder();
        }
        handleScreenChange();
        updateProfileImage();
        if (screen)
            screen->update(vm);
        applyArcs();

        if (!previewActive && currentScreen == ScreenId::Standby && standbyEnterTime > 0) {
            const ::Settings &settings = controller->getSettings();
            if (::millis() - standbyEnterTime >= static_cast<unsigned long>(settings.getStandbyBrightnessTimeout()))
                setBrightness(settings.getStandbyBrightness());
        }
    }

    if (now - lastArcTick >= anita::ARC_TICK_MS) {
        arcs.tick(lastArcTick == 0 ? anita::ARC_TICK_MS : now - lastArcTick);
        lastArcTick = now;
    }
    lv_task_handler();
}

void AnitaUI::loopProfiles() {
    if (!profileLoaded) {
        // Build into locals and swap under the lock; the UI task reads these concurrently (GM-147).
        const auto favoritedIds = profileManager->getFavoritedProfiles();
        std::vector<String> ids;
        ids.reserve(favoritedIds.size() + 1);
        ids.emplace_back(controller->getSettings().getSelectedProfile());
        for (const auto &id : favoritedIds) {
            if (std::find(ids.begin(), ids.end(), id) == ids.end())
                ids.emplace_back(id);
        }
        std::vector<Profile> profiles;
        std::vector<bool> hasImage;
        std::vector<String> validIds;
        profiles.reserve(ids.size());
        hasImage.reserve(ids.size());
        validIds.reserve(ids.size());
        const std::vector<String> imageIds = controller->isSDCard() ? profileManager->listProfileImages() : std::vector<String>{};
        for (const auto &profileId : ids) {
            Profile profile{};
            if (!profileManager->loadProfile(profileId, profile)) {
                ESP_LOGW("AnitaUI", "Skipping unreadable profile %s", profileId.c_str());
                continue;
            }
            profiles.emplace_back(std::move(profile));
            validIds.emplace_back(profileId);
            hasImage.push_back(std::find(imageIds.begin(), imageIds.end(), profileId) != imageIds.end());
        }
        {
            std::lock_guard<std::mutex> guard(profilesMutex);
            favoritedProfileIds = std::move(validIds);
            favoritedProfiles = std::move(profiles);
            favoritedHasImage = std::move(hasImage);
            const int count = static_cast<int>(favoritedProfileIds.size());
            currentProfileIdx = count == 0 ? 0 : std::min(currentProfileIdx, count - 1);
            profilesGeneration++;
        }
        profileLoaded = 1;
        rerender = true;
    }
    loadRequestedImage();
}

// SD reads stay on this task: a slow or failing card must not block rendering or overflow the UI task's stack.
void AnitaUI::loadRequestedImage() {
    String wanted;
    int request;
    {
        std::lock_guard<std::mutex> guard(imageMutex);
        wanted = imageWantedId;
        request = imageRequest;
    }
    const int generation = imageGeneration;
    if (wanted.isEmpty() || (request == imageLoadedRequest && generation == imageLoadedGeneration))
        return;
    uint8_t *pixels = profileManager->loadProfileImage(wanted);
    imageLoadedRequest = request;
    imageLoadedGeneration = generation;
    if (pixels == nullptr)
        return;
    {
        std::lock_guard<std::mutex> guard(imageMutex);
        free(imagePending);
        imagePending = pixels;
        imagePendingId = wanted;
    }
    rerender = true;
}

// Hand the previewed profile's SD image to the picker once the profile task has loaded it.
void AnitaUI::updateProfileImage() {
    if (currentScreen != ScreenId::Profiles || previewActive) {
        if (!previewActive)
            vm.previewImage = nullptr;
        return;
    }
    String id;
    bool hasImage = false;
    {
        std::lock_guard<std::mutex> guard(profilesMutex);
        if (currentProfileIdx < 0 || currentProfileIdx >= static_cast<int>(favoritedProfiles.size())) {
            vm.previewImage = nullptr;
            return;
        }
        id = favoritedProfileIds[currentProfileIdx];
        hasImage = favoritedHasImage[currentProfileIdx];
    }
    uint8_t *pixels = nullptr;
    {
        std::lock_guard<std::mutex> guard(imageMutex);
        // Only load the SD image while the picker shows it (a tap on the curve), not for every profile previewed.
        const String wanted = hasImage && profileDetailsVisible ? id : String();
        if (wanted != imageWantedId) {
            imageWantedId = wanted;
            imageRequest++;
        }
        if (imagePending != nullptr && imagePendingId == imageWantedId) {
            pixels = imagePending;
            imagePending = nullptr;
        }
    }
    if (pixels != nullptr) {
        // Alternate descriptors so LVGL sees a new source; the old pixels are freed once replaced.
        imageDscIndex ^= 1;
        lv_img_dsc_t &dsc = imageDsc[imageDscIndex];
        dsc.header.always_zero = 0;
        dsc.header.cf = LV_IMG_CF_TRUE_COLOR;
        dsc.header.w = profile_image::SIZE;
        dsc.header.h = profile_image::SIZE;
        dsc.data_size = profile_image::FILE_BYTES - profile_image::HEADER_BYTES;
        dsc.data = pixels;
        // The screen switches to the new descriptor in this render, before the old pixels are freed.
        vm.previewImage = &dsc;
        if (screen)
            screen->update(vm);
        free(imageShown);
        imageShown = pixels;
        imageShownId = id;
    } else if (imageShown != nullptr && imageShownId != id) {
        vm.previewImage = nullptr; // don't flash the previous profile's image while loading
        if (screen)
            screen->update(vm);
        free(imageShown);
        imageShown = nullptr;
        imageShownId = "";
    }
    vm.previewImage = imageShown != nullptr && imageShownId == id ? &imageDsc[imageDscIndex] : nullptr;
}

ScreenId AnitaUI::screenForMode(int mode) {
    switch (mode) {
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

void AnitaUI::onWelcomeContinue() {
    welcomeActive = false;
    changeScreen(screenForMode(mode));
}

void AnitaUI::changeScreen(ScreenId target) {
    if (previewActive)
        return;
    targetScreen = welcomeActive ? ScreenId::Welcome : target;
    brewMode = anita::BrewMode::Ready;
    rerender = true;
}

void AnitaUI::changeBrewScreenMode(anita::BrewMode newMode) {
    brewMode = newMode;
    rerender = true;
}

void AnitaUI::onProfileSwitch() {
    currentProfileIdx = 0;
    profileDetailsVisible = false;
    changeScreen(ScreenId::Profiles);
}

void AnitaUI::onNextProfile() {
    std::lock_guard<std::mutex> guard(profilesMutex);
    if (currentProfileIdx + 1 < static_cast<int>(favoritedProfileIds.size())) {
        currentProfileIdx++;
        profileDetailsVisible = false;
    }
    rerender = true;
}

void AnitaUI::onPreviousProfile() {
    if (currentProfileIdx > 0) {
        currentProfileIdx--;
        profileDetailsVisible = false;
    }
    rerender = true;
}

void AnitaUI::onProfileDetailToggle() {
    profileDetailsVisible = !profileDetailsVisible;
    rerender = true;
}

void AnitaUI::onProfileSelect() {
    String id;
    {
        std::lock_guard<std::mutex> guard(profilesMutex);
        if (currentProfileIdx >= 0 && currentProfileIdx < static_cast<int>(favoritedProfileIds.size()))
            id = favoritedProfileIds[currentProfileIdx];
    }
    if (id.isEmpty() || !profileManager->selectProfile(id)) {
        reloadProfiles();
        return;
    }
    profileDirty = false;
    changeScreen(ScreenId::Brew);
}

void AnitaUI::onVolumetricDelete() {
    controller->onVolumetricDelete();
    profileDirty = true;
}

// ---- Screen manager ----

void AnitaUI::handleScreenChange() {
    // Wait for an animated screen load to finish. Interrupting it makes LVGL 8 finish the load early and, with
    // auto-delete set, delete the screen being loaded instead of the previous one (crash on a mode change right
    // after boot). This UI never animates screen loads, but the guard stays for anything else that might.
    if (lv_disp_get_default()->scr_to_load != nullptr)
        return;
    if (screenLoaded && currentScreen == targetScreen)
        return;
    if (screenLoaded) {
        if (currentScreen == ScreenId::Brew)
            brewConfirmVisible = false; // leaving the brew screen dismisses the confirm overlay
        if (targetScreen == ScreenId::Standby) {
            standbyEnterTime = ::millis();
        } else if (currentScreen == ScreenId::Standby && !previewActive) {
            setBrightness(controller->getSettings().getMainBrightness());
        }
    }
    vm.ui.brewConfirmVisible = brewConfirmVisible;
    loadScreen(targetScreen);
    rerender = true;
}

void AnitaUI::loadScreen(ScreenId id) {
    lv_obj_t *root = lv_obj_create(nullptr);
    lv_obj_add_style(root, const_cast<lv_style_t *>(&anita::theme::styles().screen), LV_PART_MAIN);
    lv_obj_clear_flag(root, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(root, gestureCb, LV_EVENT_GESTURE, this);

    if (!previewActive)
        vm.ui.swipeHint = id == ScreenId::Brew && takeSwipeHint();
    std::unique_ptr<anita::Screen> next = anita::makeScreen(id);
    screenContext.previous = screenLoaded ? currentScreen : ScreenId::Brew;
    next->setContext(&screenContext);
    next->create(root, vm);
    next->update(vm);
    lv_scr_load(root); // instant, no animation (spec 2.5)

    if (screen)
        screen->destroy();
    if (screenRoot != nullptr)
        lv_obj_del(screenRoot);
    screen = std::move(next);
    screenRoot = root;
    currentScreen = id;
    screenLoaded = true;
}

// A swipe never clicks the control it started on (it would start a brew, a pour or "Brew anyway"), whether or not the
// screen uses the gesture. Only Standby lets it through: a swipe there wakes the machine like a tap.
void AnitaUI::gestureCb(lv_event_t *e) {
    auto *ui = static_cast<AnitaUI *>(lv_event_get_user_data(e));
    lv_indev_t *indev = lv_indev_get_act();
    if (indev == nullptr || !ui->screen)
        return;
    if (!ui->screen->clickThroughGestures())
        lv_indev_wait_release(indev);
    const lv_dir_t dir = lv_indev_get_gesture_dir(indev);
    if (dir == LV_DIR_TOP && ui->screen->swipeUpOpensMenu(ui->vm))
        anita::actions::menu();
    else if (dir == LV_DIR_LEFT || dir == LV_DIR_RIGHT)
        ui->screen->onSwipe(dir);
}

bool AnitaUI::showErrorScreen() const { return controller->isErrorState() && !controller->isUpdating(); }

// The first three Brew screens after installing this UI show "Swipe up for the menu" (spec 4).
bool AnitaUI::takeSwipeHint() {
    if (swipeHintsShown >= anita::SWIPE_HINT_COUNT)
        return false;
    swipeHintsShown++;
    Preferences prefs;
    prefs.begin(PREFS_NAMESPACE, false);
    prefs.putInt(PREFS_SWIPE_HINTS, swipeHintsShown);
    prefs.end();
    return true;
}

// The screen sets its arcs; system states override them (spec 3 states table). The override is set first, so a
// scale is only redrawn when the mode it actually shows changes (not twice per render while offline).
void AnitaUI::applyArcs() {
    if (!screen)
        return;
    const anita::SystemState state = vm.system.state;
    const bool offline = state == anita::SystemState::Starting || state == anita::SystemState::WaitingController ||
                         state == anita::SystemState::Updating || state == anita::SystemState::ProtocolMismatch;
    auto force = [offline](SideScale &scale, bool fault) {
        if (fault)
            scale.setForcedMode(SideScale::Mode::Error);
        else if (offline)
            scale.setForcedMode(SideScale::Mode::Idle);
        else
            scale.clearForcedMode();
    };
    force(arcs.temperature, vm.boiler.tempSensorFault);
    force(arcs.pressure, vm.boiler.pressureSensorFault);
    screen->updateArcs(vm, arcs);
}

// ---- ViewModel (ported from DefaultUI::update*) ----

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
    const auto dosing = SmartDose.getUIState();
    s.scaleAvailable = (currentScreen == ScreenId::Brew && dosing.state != 0) ||
                       controller->isScaleSourceHealthy(controller->getEffectiveScaleSource());
    s.setupDone = settings.isSetupDone();
    s.clock24h = settings.isClock24hFormat();

    char timeBuf[8] = "";
    char suffix[4] = "";
    // Not getLocalTime(): without a set clock (AP mode, before NTP) it delay()s 10 ms on every render.
    struct tm timeinfo;
    const time_t now = time(nullptr);
    localtime_r(&now, &timeinfo);
    if (timeinfo.tm_year > 2016 - 1900) {
        strftime(timeBuf, sizeof(timeBuf), s.clock24h ? "%H:%M" : "%I:%M", &timeinfo);
        if (!s.clock24h)
            strftime(suffix, sizeof(suffix), "%p", &timeinfo);
    }
    // No leading zero (spec 4.1): "7:42".
    anita::copyText(s.time, timeBuf[0] == '0' ? timeBuf + 1 : timeBuf);
    anita::copyText(s.timeSuffix, suffix);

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
    u.chartMode = settings.getStatusDisplayMode() == STATUS_DISPLAY_CHART && info.capabilities.pressure && isChartShot();
    u.profileDetailsVisible = profileDetailsVisible;
    {
        std::lock_guard<std::mutex> guard(profilesMutex);
        u.hasPrevProfile = currentProfileIdx > 0;
        u.hasNextProfile = currentProfileIdx + 1 < static_cast<int>(favoritedProfileIds.size());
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
    updateHeatEta(b.currentTemp, b.targetTemp, ::millis());
    b.heatEtaS = heatEtaS;
    b.tempSensorFault = controller->isErrorState() && controller->getError() == ERROR_CODE_RUNAWAY;
    b.pressureSensorFault = false; // the controller reports no pressure sensor fault yet
    out.steamTarget = dual ? controller->getTargetSteamTemp() : controller->getTargetTemp();
    out.waterTarget = controller->getTargetTemp();
}

// Rough "ready in about N min": heating rate over the last 15 s.
void AnitaUI::updateHeatEta(float current, float target, unsigned long now) {
    if (target <= 0.0f || current >= target - 0.5f) {
        heatEtaS = current >= target - 0.5f && target > 0.0f ? 0 : -1;
        etaRefTime = 0;
        return;
    }
    if (etaRefTime == 0) {
        etaRefTime = now;
        etaRefTemp = current;
        return;
    }
    if (now - etaRefTime < HEAT_ETA_WINDOW_MS)
        return;
    const float rate = (current - etaRefTemp) / ((now - etaRefTime) / 1000.0f);
    heatEtaS = rate >= HEAT_ETA_MIN_RATE ? static_cast<int>((target - current) / rate) : -1;
    etaRefTime = now;
    etaRefTemp = current;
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
        // The profile task always puts the selected profile first.
        out.selected.hasImage = !favoritedProfileIds.empty() && favoritedProfileIds[0] == selected.id && favoritedHasImage[0];
        const int count = static_cast<int>(favoritedProfiles.size());
        if (count > 0 && currentProfileIdx >= 0 && currentProfileIdx < count) {
            anita::fillProfile(out.preview, favoritedProfiles[currentProfileIdx]);
            out.preview.hasImage = favoritedHasImage[currentProfileIdx];
            anita::copyText(out.previousName, currentProfileIdx > 0 ? favoritedProfiles[currentProfileIdx - 1].label.c_str() : "");
            anita::copyText(out.nextName,
                            currentProfileIdx + 1 < count ? favoritedProfiles[currentProfileIdx + 1].label.c_str() : "");
            populated = true;
        }
    }
    if (!populated) {
        out.preview = out.selected;
        out.preview.dirty = false;
        out.previousName[0] = '\0';
        out.nextName[0] = '\0';
    }
}

// Pro hardware shows the chart for every brew except utility profiles; prefer the running brew's profile.
bool AnitaUI::isChartShot() {
    if (!initialized || profileManager == nullptr)
        return false;
    std::lock_guard<std::recursive_mutex> guard(controller->getProcessLock());
    Process *process = controller->getProcess();
    if (process == nullptr)
        process = controller->getLastProcess();
    if (process != nullptr && process->getType() == MODE_BREW)
        return !static_cast<BrewProcess *>(process)->profile.utility;
    return !profileManager->getSelectedProfile().utility;
}

// Mirror the live BrewProcess (as DefaultUI::updateBrewProcess did for brew_process_info).
void AnitaUI::fillBrew(ViewModel &out) {
    if (!initialized)
        return;
    anita::BrewVM &b = out.brew;
    b.shotMaxPressure = shots.maxPressure();
    b.shotAvgFlow = shots.avgFlow();

    // Hold the process lock across every deref below; the logic/AsyncTCP/BLE tasks delete the process at any
    // time (GM-147).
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
    b.isUtility = bp->profile.utility;
    b.phaseIsBrew = phase.phase == PhaseType::PHASE_TYPE_BREW;
    b.phaseIndex = static_cast<int>(bp->phaseIndex);
    b.phaseCount = static_cast<int>(bp->profile.phases.size());
    b.phaseTargetPressure = phase.pumpIsSimple ? 0.0f : std::max(0.0f, phase.pumpAdvanced.pressure);
    if (active)
        anita::copyText(b.phaseName, phase.name.c_str());
    else if (controller->getSettings().isDelayAdjust() && !b.complete)
        anita::copyText(b.phaseName, "Calibrating");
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
    if (!b.volumetric && b.phaseIndex > 0 && b.targetTimeS > 0.0f) {
        float start = 0.0f;
        for (int i = 0; i < b.phaseIndex; i++)
            start += bp->profile.phases[i].duration;
        b.phaseStartFraction = start / b.targetTimeS;
    }
}

// Samples the running shot every 250 ms for the chart (ported from DefaultUI::updateShotChart).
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
    // Advance by the interval, not to now, so the coarse UI tick doesn't stretch time.
    const bool behind = shots.lastSample == 0 || now - shots.lastSample >= 2 * anita::ShotRecorder::INTERVAL_MS;
    shots.lastSample = behind ? now : shots.lastSample + anita::ShotRecorder::INTERVAL_MS;
    shots.add(controller->getCurrentPressure(), controller->getCurrentPumpFlow(),
              volumetric ? static_cast<float>(bp->currentVolume) : NAN, shots.phasePending);
    shots.phasePending = false;
}

#ifdef GAGGIMATE_SIM
void AnitaUI::setPreview(ScreenId target, const ViewModel &preview) {
    previewActive = false;
    welcomeActive = false;
    targetScreen = target;
    vm = preview;
    brewMode = preview.ui.brewAdjust ? anita::BrewMode::Adjust : anita::BrewMode::Ready;
    brewConfirmVisible = preview.ui.brewConfirmVisible;
    previewActive = true;
    rerender = true;
    lv_anim_del_all(); // no setpoint animation in a screenshot
    handleScreenChange();
    if (screen)
        screen->update(vm);
    applyArcs();
    arcs.snap();
}
#endif

void AnitaUI::loopTask(void *arg) {
    auto *ui = static_cast<AnitaUI *>(arg);
    while (true) {
        ui->loop();
        vTaskDelay(25 / portTICK_PERIOD_MS);
    }
}

void AnitaUI::profileLoopTask(void *arg) {
    auto *ui = static_cast<AnitaUI *>(arg);
    while (true) {
        ui->loopProfiles();
        vTaskDelay(25 / portTICK_PERIOD_MS);
    }
}
