// Hand-written LVGL touch UI in the "Manometer" design (docs/design/final/spec.md), replacing the EEZ UI.
// Same lifecycle and public surface as DefaultUI towards the Controller, the WebUI plugin and the simulator:
// a FreeRTOS render task on core 1 (every 25 ms), a profile loader task on core 0, the same plugin events and
// the same screen changes. Each render fills a ViewModel from the Controller and hands it to the current screen.
#ifndef ANITAUI_H
#define ANITAUI_H

#include "ShotRecorder.h"
#include "ViewModel.h"
#include "screens/Screen.h"
#include "widgets/SideArcs.h"
#include <Preferences.h>
#include <atomic>
#include <display/core/PluginManager.h>
#include <display/core/ProfileManager.h>
#include <display/core/SystemInfo.h>
#include <display/core/constants.h>
#include <display/core/utils.h>
#include <display/drivers/Driver.h>
#include <display/models/profile.h>
#include <memory>
#include <mutex>
#include <vector>

class Controller;

namespace anita {
enum class BrewMode : uint8_t { Ready, Adjust };
constexpr int RERENDER_INTERVAL_IDLE = 2500;
constexpr int RERENDER_INTERVAL_ACTIVE = 100;
constexpr uint32_t ARC_TICK_MS = 100; // side arc smoothing at 10 Hz
constexpr int SWIPE_HINT_COUNT = 3;   // Brew screens that show "Swipe up for the menu" (spec 4)
} // namespace anita

class AnitaUI {
  public:
    AnitaUI(Controller *controller, Driver *driver, PluginManager *pluginManager);

    // Default work methods
    void init();
    void loop();
    void loopProfiles();

    // Interface methods (called from anita::actions, the Controller and plugins)
    void changeScreen(anita::ScreenId screen);
    void onWelcomeContinue();
    anita::ScreenId getCurrentScreen() const { return currentScreen; }

    void changeBrewScreenMode(anita::BrewMode mode);
    void onProfileSwitch();
    void onNextProfile();
    void onPreviousProfile();
    void onProfileSelect();
    void onProfileDetailToggle();
    void setBrightness(int brightness) {
        if (panelDriver)
            panelDriver->setBrightness(brightness);
    }

    void onVolumetricDelete();
    // Flush started from the touch control; loop() releases it once the pointer lifts (GM-201).
    void onTouchFlushStart() { touchFlushHeld = true; }

    // Brew confirmation overlay, shown when the controller asks to confirm a brew start.
    void setBrewConfirmVisible(bool visible) {
        brewConfirmVisible = visible;
        rerender = true;
    }
    bool isBrewConfirmVisible() const { return brewConfirmVisible; }

    void markDirty() { rerender = true; }
    void markProfileDirty() { profileDirty = true; }
    void markProfileClean() { profileDirty = false; }

    // The Manometer design has one light theme; kept for interface parity with DefaultUI.
    void applyTheme() {}

    bool isTaskHealthy() const {
        return is_task_healthy(eTaskGetState(taskHandle)) && is_task_healthy(eTaskGetState(profileTaskHandle));
    }

#ifdef GAGGIMATE_SIM
    // Simulator only: freeze the UI on a screen with a hand-made ViewModel (deterministic screenshots).
    // Controller events no longer change the screen and the ViewModel is not refilled from the Controller.
    void setPreview(anita::ScreenId screen, const anita::ViewModel &vm);
    anita::ShotRecorder &shotRecorder() { return shots; }
#endif

  private:
    void setupPanel();
    void handleScreenChange();
    void loadScreen(anita::ScreenId id);
    void applyArcs();
    static anita::ScreenId screenForMode(int mode);
    static void gestureCb(lv_event_t *e);
    bool takeSwipeHint();
    // A controller fault shows the Error screen, except during an OTA (Standby shows its progress).
    bool showErrorScreen() const;

    // ViewModel filling (ported from DefaultUI::update*)
    void fillViewModel(anita::ViewModel &vm);
    void fillSystem(anita::ViewModel &vm, const SystemInfo &info);
    void fillNetwork(anita::SystemVM &s);
    void fillWarnings(anita::ViewModel &vm);
    void fillProfiles(anita::ViewModel &vm);
    void fillBoiler(anita::ViewModel &vm, bool dualBoiler);
    void fillBrew(anita::ViewModel &vm);
    void fillUi(anita::ViewModel &vm, const SystemInfo &info);
    String accessQrContent() const;
    void updateShotRecorder();
    void updateHeatEta(float current, float target, unsigned long now);
    bool isChartShot();

    // Profile image: the UI task asks for an id, the profile task loads it from SD into PSRAM and hands it over.
    void updateProfileImage();
    void loadRequestedImage();
    std::mutex imageMutex;
    String imageWantedId;            // UI -> loader
    int imageRequest = 0;            // bumped whenever imageWantedId changes
    uint8_t *imagePending = nullptr; // loader -> UI
    String imagePendingId;
    std::atomic<int> imageGeneration{0}; // bumped when an image is uploaded or removed
    int imageLoadedRequest = -1;         // loader-only
    int imageLoadedGeneration = -1;
    lv_img_dsc_t imageDsc[2] = {};
    uint8_t imageDscIndex = 0;
    uint8_t *imageShown = nullptr; // UI-only
    String imageShownId;

    void reloadProfiles() { profileLoaded = 0; }

    Driver *panelDriver = nullptr;
    Controller *controller;
    PluginManager *pluginManager;
    ProfileManager *profileManager = nullptr;

    // State fed by events
    int updateAvailable = false;
    int otaProgress = -1;
    int apActive = false;
    int initialized = false;
    bool welcomeActive = false; // first-run welcome screen, shown until setup is done or skipped
    int mode = MODE_STANDBY;
    float pressure = 0.0f;
    float currentTemp = 0.0f;
    float targetTemp = 0.0f;
    double activeWeight = 0.0;

    bool rerender = false;
    std::atomic<bool> networkDirty{true}; // IP, network, hostname and QR are refilled only after a change
    bool lastWifi = false;
    int swipeHintsShown = 0; // persisted: the hint shows on the first SWIPE_HINT_COUNT Brew screens
    static constexpr const char *PREFS_NAMESPACE = "anitaui";
    static constexpr const char *PREFS_SWIPE_HINTS = "swipeHints";
    bool touchFlushHeld = false;
    unsigned long lastRender = 0;
    unsigned long lastArcTick = 0;
    anita::BrewMode brewMode = anita::BrewMode::Ready;
    bool brewConfirmVisible = false;
    bool profileDetailsVisible = false;
    int profileDirty = 0;

    // Heating ETA
    float etaRefTemp = 0.0f;
    unsigned long etaRefTime = 0;
    int heatEtaS = -1;

    // Profiles (favourites, the selected one first), rebuilt by the profile task (GM-147).
    int currentProfileIdx = 0;
    std::atomic<int> profileLoaded{0};
    std::mutex profilesMutex;
    std::vector<String> favoritedProfileIds;
    std::vector<Profile> favoritedProfiles;
    std::vector<bool> favoritedHasImage;
    int profilesGeneration = 0;

    // Screens
    anita::ViewModel vm;
    anita::SideArcs arcs;
    anita::ShotRecorder shots;
    anita::ScreenContext screenContext;
    std::unique_ptr<anita::Screen> screen;
    lv_obj_t *screenRoot = nullptr;
    anita::ScreenId targetScreen = anita::ScreenId::Standby;
    anita::ScreenId currentScreen = anita::ScreenId::Standby;
    bool screenLoaded = false;
    bool previewActive = false;

    // Standby brightness control
    unsigned long standbyEnterTime = 0;

    xTaskHandle taskHandle;
    static void loopTask(void *arg);
    xTaskHandle profileTaskHandle;
    static void profileLoopTask(void *arg);
};

#endif // ANITAUI_H
