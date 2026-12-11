// Per-screen interface of the Anita UI (v3, docs/design/v2/spec.md). Every screen lives in its own file
// (screens/<Name>Screen.cpp) with a factory make<Name>Screen(); AnitaUI creates the screen on entry and deletes it
// on exit. The ground and Bloom, the edge arcs and the one disc are persistent (AnitaUI); a screen holds only its
// words and touch targets, in a transparent full-screen container, and tells the disc what it wants.
//
// Lifecycle (all on the UI task, LVGL locked):
//   create(root, vm)  build the widgets as children of root. Bind controls to anita::actions.
//   update(vm)        on every render (10 Hz while active, or when dirty). Touch LVGL only when a value changed.
//                     Call ctx->disc->set(...) here.
//   tick(vm, dtMs)    about 30 Hz: short animations (searching pulse, the power button's hold ring, fades).
//   destroy()         release anything that is not an LVGL child of root.
#pragma once

#include "../ViewModel.h"
#include <lvgl.h>
#include <memory>

namespace anita {

class ShotRecorder;
class Disc;

enum class ScreenId : uint8_t {
    Standby,  // the always-on clock and the woken clock; also update and heater tuning progress
    Menu,     // the hub: Brew, Steam, Water, flush, info, power
    Brew,     // heating / ready / resting / cooling; Adjust (vm.ui.brewAdjust); the brew-anyway question
    Status,   // brewing / done / flush
    Steam,
    Water,
    Grind,
    Info,
    Settings, // the screen's own settings, one per page (gear on the menu)
    Profiles, // picker
    Welcome,  // first run
    Error,    // problems: too hot, sensor, controller link, version mismatch
    Count
};

const char *screenName(ScreenId id);

// Shared things a screen may use, owned by AnitaUI.
struct ScreenContext {
    const ShotRecorder *shots = nullptr; // live shot samples for the chart page
    ScreenId previous = ScreenId::Brew;  // the screen shown before this one
    Disc *disc = nullptr;                // the one disc
    Disc *disc2 = nullptr;               // Done only: Steam beside Again (the one disc moves to 186)
};

class Screen {
  public:
    virtual ~Screen() = default;

    virtual void create(lv_obj_t *root, const ViewModel &vm) = 0;
    virtual void update(const ViewModel &vm) = 0;
    virtual void tick(const ViewModel &vm, uint32_t dtMs) {}
    virtual void destroy() {}

    // Swipes: up or down (back), left or right. Return true when handled.
    virtual bool onSwipe(lv_dir_t dir) { return false; }
    // A tap on the screen outside every control (Standby wakes, Done dismisses).
    virtual void onBackgroundTap() {}
    // Whether the status row icons act in place only (machine off: they never open Info).
    void setContext(const ScreenContext *context) { ctx_ = context; }

  protected:
    const ScreenContext *ctx_ = nullptr;
};

std::unique_ptr<Screen> makeScreen(ScreenId id);

std::unique_ptr<Screen> makeStandbyScreen();
std::unique_ptr<Screen> makeMenuScreen();
std::unique_ptr<Screen> makeBrewScreen();
std::unique_ptr<Screen> makeStatusScreen();
std::unique_ptr<Screen> makeSteamScreen();
std::unique_ptr<Screen> makeWaterScreen();
std::unique_ptr<Screen> makeGrindScreen();
std::unique_ptr<Screen> makeInfoScreen();
std::unique_ptr<Screen> makeSettingsScreen();
void setSettingsFirstPage(int page); // the page the next Settings screen opens on (the simulator's previews)
std::unique_ptr<Screen> makeProfilesScreen();
std::unique_ptr<Screen> makeWelcomeScreen();
std::unique_ptr<Screen> makeErrorScreen();

} // namespace anita
