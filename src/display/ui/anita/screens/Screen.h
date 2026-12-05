// Per-screen interface of the Anita UI. Every screen lives in its own file (screens/<Name>Screen.cpp) with a
// factory make<Name>Screen(); AnitaUI's screen manager creates the screen on entry and deletes it on exit.
//
// Lifecycle (all on the UI task, LVGL locked):
//   create(root, vm)  build the widgets as children of root (a fresh paper screen object). Bind controls to
//                     anita::actions with onClick(). Do not keep pointers to other screens.
//   update(vm)        called on every render (10 Hz while active, 0.4 Hz idle, or when dirty). Only touch
//                     LVGL when a value changed (theme::setText, Numeral::set and the widgets already skip
//                     unchanged values).
//   updateArcs(vm, a) set the side arcs for this screen (mode, value, setpoint). Called after update().
//   destroy()         release anything that is not an LVGL child of root (timers, anims on this, heap).
//                     The manager deletes root afterwards.
#pragma once

#include "../ViewModel.h"
#include <lvgl.h>
#include <memory>

namespace anita {

class SideArcs;
class ShotRecorder;

enum class ScreenId : uint8_t {
    Standby,  // clock, state line, logo; also the system states (waiting, mismatch, updating, autotune)
    Menu,     // index of modes
    Brew,     // ready / adjust (vm.ui.brewAdjust) / confirm overlay (vm.ui.brewConfirmVisible)
    Status,   // brewing / done (vm.brew.complete) / chart mode (vm.ui.chartMode)
    Steam,
    Water,
    Grind,
    Info,
    Profiles, // picker
    Welcome,  // first run
    Error,    // fault (SYSTEM_ERROR), e.g. temperature runaway
    Count
};

const char *screenName(ScreenId id);

// Shared things a screen may read, owned by AnitaUI.
struct ScreenContext {
    const ShotRecorder *shots = nullptr; // live shot samples for the chart mode
    ScreenId previous = ScreenId::Brew;  // the screen shown before this one (Menu marks it as current)
};

class Screen {
  public:
    virtual ~Screen() = default;

    virtual void create(lv_obj_t *root, const ViewModel &vm) = 0;
    virtual void update(const ViewModel &vm) = 0;
    virtual void destroy() {}

    // Default: temperature ok (current, index at the target), pressure idle.
    virtual void updateArcs(const ViewModel &vm, SideArcs &arcs);
    // Swipe up opens the Menu (spec 4: Brew, Status after completion, Steam, Water, Grind, Info, Profiles).
    virtual bool swipeUpOpensMenu(const ViewModel &vm) const { return false; }
    // Swipe left / right (Profiles: next / previous). Returns true when handled.
    virtual bool onSwipe(lv_dir_t dir) { return false; }
    // By default a swipe cancels the click on the control it started on. Standby keeps it: a swipe there wakes.
    virtual bool clickThroughGestures() const { return false; }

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
std::unique_ptr<Screen> makeProfilesScreen();
std::unique_ptr<Screen> makeWelcomeScreen();
std::unique_ptr<Screen> makeErrorScreen();

} // namespace anita
