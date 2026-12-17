// Hand-written LVGL touch UI in the v3 "Copper, minimal" design (docs/design/v2/spec.md, prototype
// docs/design/v2/prototype/index.html), replacing the EEZ UI. Same lifecycle and public surface as DefaultUI towards
// the Controller, the WebUI plugin and the simulator: a FreeRTOS render task on core 1, a profile loader task on
// core 0, the same plugin events and the same screen changes.
//
// One persistent LVGL screen holds, bottom to top: the ground and Bloom (widgets/Bloom), the current screen's words
// in a transparent container, the two edge arcs and the one disc. Every render fills a ViewModel from the
// Controller and hands it to the current screen; the Bloom, the arcs and the disc are stepped here at up to 20 fps.
#ifndef ANITAUI_H
#define ANITAUI_H

#include "ShotRecorder.h"
#include "ViewModel.h"
#include "screens/Screen.h"
#include "widgets/Bloom.h"
#include "widgets/Disc.h"
#include "widgets/EdgeArcs.h"
#include "widgets/ErrorPopup.h"
#include "widgets/HoldRing.h"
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
constexpr int RERENDER_INTERVAL_IDLE = 1000;
constexpr int RERENDER_INTERVAL_ACTIVE = 100;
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
    const anita::ViewModel &viewModel() const { return vm; }

    void changeBrewScreenMode(anita::BrewMode mode);
    void onProfileSwitch();  // open the picker on the selected profile
    void onNextProfile();    // Brew: select the next favourite
    void onPreviousProfile();
    void onPickerStep(int dir);
    void onProfileSelect();  // picker: select the previewed profile
    void setBrightness(int brightness) {
        if (panelDriver)
            panelDriver->setBrightness(brightness);
    }

    // v3 UI state
    void onPowerOn();
    void onPowerOff();
    void wake();
    void openInfo();
    void closeInfo();
    void onWifiSearch();
    void onScaleSearch();
    void onTare();
    void showNextWarning();
    void showMessage(const char *text, uint32_t ms);
    void showError(const char *title, const char *message); // the round popup with X (UI task only)
    void setFlushReturn(anita::ScreenId screen) { flushReturn = screen; }
    // Start on Done: the next shot runs on a fresh Status screen, the flower closing into the bud again.
    void restartShot();
    void settingsEdited() { // a value changed on the Settings screen: show it and apply it now
        rerender = true;
        appliedBrightness = -1;
    }
    void setAdjustField(int field) {
        adjustField_ = field;
        rerender = true;
    }
    int adjustField() const { return adjustField_; }

    // Brew confirmation question, shown when the controller asks to confirm a brew start.
    void setBrewConfirmVisible(bool visible) {
        brewConfirmVisible = visible;
        rerender = true;
    }
    bool isBrewConfirmVisible() const { return brewConfirmVisible; }

    void markDirty() { rerender = true; }
    void markProfileDirty() { profileDirty = true; }
    void markProfileClean() { profileDirty = false; }

    // One theme; kept for interface parity with DefaultUI.
    void applyTheme() {}

    bool isTaskHealthy() const {
        return is_task_healthy(eTaskGetState(taskHandle)) && is_task_healthy(eTaskGetState(profileTaskHandle));
    }

#ifdef GAGGIMATE_SIM
    // Simulator only: freeze the UI on a screen with a hand-made ViewModel (deterministic screenshots).
    void setPreview(anita::ScreenId screen, const anita::ViewModel &vm);
    anita::ShotRecorder &shotRecorder() { return shots; }
#endif

  private:
    void setupPanel();
    void handleScreenChange();
    void loadScreen(anita::ScreenId id);
    anita::ScreenId screenForMode(int mode) const;
    anita::ScreenId systemScreen() const;
    static void gestureCb(lv_event_t *e);
    static void backgroundCb(lv_event_t *e);
    bool showErrorScreen() const;

    // ViewModel filling
    void fillViewModel(anita::ViewModel &vm);
    void fillSystem(anita::ViewModel &vm, const SystemInfo &info);
    void fillNetwork(anita::SystemVM &s);
    void fillWarnings(anita::ViewModel &vm);
    void fillProfiles(anita::ViewModel &vm);
    void fillBoiler(anita::ViewModel &vm, bool dualBoiler);
    void fillBrew(anita::ViewModel &vm);
    void fillUi(anita::ViewModel &vm, const SystemInfo &info);
    void fillLocal(anita::ViewModel &vm, unsigned long now);
    String accessQrContent() const;
    void updateShotRecorder();
    void trackMoments(unsigned long now);

    // The persistent layers
    void animate(unsigned long now);
    void stepBloom(float dt, unsigned long now);
    void updateArcs(float dt, unsigned long now);
    void protectOverlays();
    void applyBrightness();
    void applyRotation();
    void updateBloomBuffer();
    void collectErrors();
    bool inShot() const;
    bool holdable() const;
    void trackHold(unsigned long now);
    void logStats(unsigned long now);
#ifdef ANITA_BLOOM_DEMO
    void demo(unsigned long now);
#endif
    uint16_t *directFb = nullptr;
    bool rotated = false;

    void reloadProfiles() { profileLoaded = 0; }
    int selectedIndexLocked() const;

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
    double activeWeight = 0.0;

    bool rerender = false;
    std::atomic<bool> networkDirty{true};
    bool lastWifi = false;
    unsigned long lastRender = 0;
    anita::BrewMode brewMode = anita::BrewMode::Ready;
    bool brewConfirmVisible = false;
    int profileDirty = 0;

    // v3 UI state (vm.local is filled from it)
    char message[48] = "";
    unsigned long messageUntil = 0;
    int warningIndex = 0;
    bool landOnMenu = false;
    bool awake = true;
    unsigned long readyAt = 0;
    bool wasOffTarget = true;
    unsigned long doneAt = 0;
    bool wasBrewActive = false;
    float dipFrom = NAN;
    bool lastValid = false;
    float lastTimeS = 0, lastWeight = 0;
    uint8_t lastZone = 1;
    float lastDripS = 0;
    uint32_t firstDropMs = 0; // the shot's elapsed time when the scale first passed 1 g (0 = not yet)
    bool tareSeen = false;    // the scale read ~0 since the start: before that it may still carry the cup
    std::atomic<bool> brewStartPending{false}; // set by controller:brew:start (any task), taken by the UI task
    std::atomic<bool> careCheckPending{false}; // power on: say once if a backflush or descale is due (UI task)
    void checkCare();
    bool startedThisFrame = false;
    unsigned long scaleSearchUntil = 0, wifiSearchUntil = 0, tareAt = 0;
    anita::ScreenId infoFrom = anita::ScreenId::Menu;
    anita::ScreenId flushReturn = anita::ScreenId::Count;
    int adjustField_ = 2;
    bool chart = false;
    bool lastProcessUtility = false;
    int appliedBrightness = -1;

    // Profiles (favourites in their saved order, the selected one added in front if it is not one), rebuilt by the
    // profile task (GM-147).
    int currentProfileIdx = 0; // picker position
    std::atomic<int> profileLoaded{0};
    mutable std::mutex profilesMutex;
    std::vector<String> favoritedProfileIds;
    std::vector<Profile> favoritedProfiles;

    // Screens
    anita::ViewModel vm;
    anita::ShotRecorder shots;
    anita::ScreenContext screenContext;
    std::unique_ptr<anita::Screen> screen;
    lv_obj_t *scr = nullptr;     // the persistent screen
    lv_obj_t *content = nullptr; // the current screen's container
    anita::Bloom bloom;
    anita::EdgeArcs arcs;
    anita::Disc disc;
    anita::Disc disc2; // Done: Steam at 294 beside Again
    anita::ErrorPopup errors;
    bool popupShown = false;
    // hold anywhere to turn off (round 13): the press, where it started, whether its release was taken from LVGL
    anita::HoldRing holdRing;
    unsigned long holdAt = 0;
    lv_point_t holdFrom = {0, 0};
    bool holdPressed = false, holdClaimed = false, ringShown = false;
    float holdK = 0;
    bool warningError[static_cast<int>(anita::Warning::Count)] = {};
    std::atomic<bool> scanEmpty{false}, tuneFailed{false}; // set by plugin events, shown on the UI task
    anita::ScreenId targetScreen = anita::ScreenId::Standby;
    anita::ScreenId currentScreen = anita::ScreenId::Standby;
    bool screenLoaded = false;
    bool reloadScreen = false; // restartShot(): the same screen, built again
    bool previewActive = false;

    // Bloom state (one flower for the whole day, spec v3.3)
    struct BloomState {
        float p = 0.36f, rot = 0, w = 0, br = 0, bt = 0, grams = 0, gramsV = 0;
        float tweenFrom = 0;
        unsigned long tweenAt = 0;
        uint32_t tweenMs = 0;
        bool shot = false;
    } bl;
    float arcHi = 140;
    float arcMelt = 1;
    unsigned long lastAnim = 0, lastField = 0;
    float fieldPeriodMs = 50;
    // stats
    unsigned long statsAt = 0;
    uint32_t statFrames = 0, statFieldUs = 0;
    uint64_t statBusyUs = 0, statLvglUs = 0;

    xTaskHandle taskHandle;
    static void loopTask(void *arg);
    xTaskHandle profileTaskHandle;
    static void profileLoopTask(void *arg);
};

#endif // ANITAUI_H
