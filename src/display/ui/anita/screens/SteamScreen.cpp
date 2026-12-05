// Steam (spec 4.9, screen-09-steam.png).
//
// Old EEZ SteamScreen, kept function by function:
// - title "Steam"                                  -> title
// - target temperature, "Off" on a dual boiler     -> hero "135 °C", "Steam is off" in its place
//   with the steam heater off
// - - / + (onSteamTempLower / Raise), disabled     -> secondary circles, disabled (grad) when off
//   on a dual boiler with the heater off
// - steam toggle (onSimpleProcessToggle), hidden   -> dual boiler: primary circle, steam glyph / stop while
//   when !ui_flags.active && !system.dual_boiler,     the heater runs, "Start steam" / "Stop steam". Single
//   checked while the heater runs                     boiler (where the toggle did nothing in steam mode): no
//                                                     control, the caption slot reads "Use the steam knob" /
//                                                     "Turn the steam knob off" while steaming
// - dials: menu icon (onMenuClick), swipe up       -> swipe up opens the Menu (AnitaUI gesture)
// New: state line "Heating, now 128 °C" / "Ready" / "Steaming".
#include "ScreenKit.h"

namespace anita {

namespace {

// The digit fonts' LVGL line box puts the hero 14 px higher than the mockup's CSS box, and the title 2 px lower
// (measured against screen-09). Spec tops plus these offsets land on the mockup.
constexpr lv_coord_t HERO_DY = 14;
constexpr lv_coord_t TITLE_DY = -2;

constexpr lv_coord_t TITLE_TOP = 72 + TITLE_DY;
constexpr lv_coord_t HERO_TOP = 144 + HERO_DY;
constexpr lv_coord_t OFF_TOP = 178; // "Steam is off" (title 34) centred on the hero's visual centre (about 196)
constexpr lv_coord_t STEP_Y = 200;
constexpr lv_coord_t STATE_TOP = 272;
constexpr lv_coord_t CONTROL_Y = 384;
constexpr lv_coord_t CAPTION_TOP = 428;

// Within this many degrees below the target the boiler counts as ready.
constexpr float READY_BAND_C = 3.0f;

const char *const DEGREES = "\xC2\xB0"
                            "C";

class SteamScreen : public Screen {
  public:
    void create(lv_obj_t *root, const ViewModel &vm) override {
        const theme::Styles &s = theme::styles();
        title = theme::label(root, &s.title, "Steam");
        theme::placeCentered(title, TITLE_TOP);

        hero.create(root, &s.hero, &s.unit, theme::CENTER, HERO_TOP);
        off = theme::label(root, &s.title, "Steam is off");
        theme::placeCentered(off, OFF_TOP);
        theme::setVisible(off, false);

        minus.create(root, ActionCircle::Kind::Secondary, 84, STEP_Y, Glyph::Minus, nullptr, actions::steamTempLower);
        plus.create(root, ActionCircle::Kind::Secondary, 396, STEP_Y, Glyph::Plus, nullptr, actions::steamTempRaise);

        state = theme::label(root, &s.state, "");
        theme::placeCentered(state, STATE_TOP);

        toggle.create(root, ActionCircle::Kind::Primary, theme::CENTER, CONTROL_Y, Glyph::Steam, "Start steam",
                      actions::simpleProcessToggle, CAPTION_TOP);
        knobHint = theme::label(root, &s.label, "Use the steam knob");
        theme::placeCentered(knobHint, CAPTION_TOP);
        theme::setVisible(knobHint, false);
    }

    void update(const ViewModel &vm) override {
        const bool dual = vm.system.dualBoiler;
        // Dual boiler with the steam heater off: no target to show or change (old "Off" label, disabled -/+).
        const bool heaterOff = dual && !vm.ui.steamActive;

        char num[12];
        hero.set(fmtNum(num, sizeof(num), vm.steamTarget, 0), DEGREES);
        hero.setVisible(!heaterOff);
        theme::setVisible(off, heaterOff);
        minus.setEnabled(!heaterOff);
        plus.setEnabled(!heaterOff);

        if (heaterOff) {
            theme::setVisible(state, false);
        } else {
            theme::setVisible(state, true);
            const float current = vm.boiler.currentTemp;
            const float target = vm.steamTarget;
            if (!dual && vm.ui.active)
                theme::setText(state, "Steaming");
            else if (target > 0.0f && current < target - READY_BAND_C)
                theme::setTextFmt(state, "Heating, now %d %s", static_cast<int>(lroundf(current)), DEGREES);
            else
                theme::setText(state, "Ready");
        }

        // On a dual boiler the control toggles the steam heater. On a single boiler the steam knob starts and
        // stops steaming (the controller ignores the toggle in steam mode), so the caption slot says so instead.
        toggle.setVisible(dual);
        theme::setVisible(knobHint, !dual);
        if (dual) {
            toggle.setGlyph(vm.ui.active ? Glyph::Stop : Glyph::Steam);
            toggle.setCaption(vm.ui.active ? "Stop steam" : "Start steam");
        } else {
            theme::setText(knobHint, vm.ui.active ? "Turn the steam knob off" : "Use the steam knob");
        }
    }

    // Temperature ok with the index at the steam target (none while a dual boiler's steam heater is off);
    // pressure idle. A target change from - / + moves the index with the 200 ms ease (spec 2.5).
    void updateArcs(const ViewModel &vm, SideArcs &arcs) override {
        arcs.temperature.setMode(SideScale::Mode::Ok);
        arcs.temperature.setValue(vm.boiler.currentTemp);
        arcs.temperature.setSetpoint(vm.steamTarget > 0.0f ? vm.steamTarget : NAN, arcsPrimed);
        arcs.pressure.setMode(SideScale::Mode::Idle);
        arcs.pressure.setValue(0);
        arcs.pressure.setSetpoint(NAN);
        arcsPrimed = true;
    }

    bool swipeUpOpensMenu(const ViewModel &) const override { return true; }

  private:
    lv_obj_t *title = nullptr;
    lv_obj_t *off = nullptr;
    lv_obj_t *state = nullptr;
    lv_obj_t *knobHint = nullptr;
    Numeral hero;
    ActionCircle minus, plus, toggle;
    bool arcsPrimed = false; // first arcs update on this screen jumps, later target changes animate
};

} // namespace

std::unique_ptr<Screen> makeSteamScreen() { return std::unique_ptr<Screen>(new SteamScreen()); }

} // namespace anita
