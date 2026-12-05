// Hot water (spec 4.10, screen-10-water.png). Same layout as Steam.
//
// Old EEZ WaterScreen, kept function by function:
// - title "Water"                                 -> title "Hot water"
// - target temperature (boiler.target_temperature) -> hero "90 °C"
// - - / + (onSteamTempLower / Raise)              -> secondary circles, same actions
// - start button (onSimpleProcessToggle),         -> primary circle, play / stop while active,
//   checked while ui_flags.active                    caption "Pour" / "Stop"
// - dials: menu icon (onMenuClick), swipe up      -> swipe up opens the Menu (AnitaUI gesture)
// New: state line "Heating, now 84 °C" / "Ready" / "Pouring".
#include "ScreenKit.h"

namespace anita {

namespace {

// The digit fonts' LVGL line box puts the hero 14 px higher than the mockup's CSS box, and the title 2 px lower
// (measured against screen-10). Spec tops plus these offsets land on the mockup.
constexpr lv_coord_t HERO_DY = 14;
constexpr lv_coord_t TITLE_DY = -2;

constexpr lv_coord_t TITLE_TOP = 72 + TITLE_DY;
constexpr lv_coord_t HERO_TOP = 144 + HERO_DY;
constexpr lv_coord_t STEP_Y = 200;
constexpr lv_coord_t STATE_TOP = 272;
constexpr lv_coord_t CONTROL_Y = 384;
constexpr lv_coord_t CAPTION_TOP = 428;

// Within this many degrees below the target the boiler counts as ready.
constexpr float READY_BAND_C = 3.0f;

const char *const DEGREES = "\xC2\xB0"
                            "C";

class WaterScreen : public Screen {
  public:
    void create(lv_obj_t *root, const ViewModel &vm) override {
        const theme::Styles &s = theme::styles();
        title = theme::label(root, &s.title, "Hot water");
        theme::placeCentered(title, TITLE_TOP);

        hero.create(root, &s.hero, &s.unit, theme::CENTER, HERO_TOP);
        minus.create(root, ActionCircle::Kind::Secondary, 84, STEP_Y, Glyph::Minus, nullptr, actions::steamTempLower);
        plus.create(root, ActionCircle::Kind::Secondary, 396, STEP_Y, Glyph::Plus, nullptr, actions::steamTempRaise);

        state = theme::label(root, &s.state, "");
        theme::placeCentered(state, STATE_TOP);

        pour.create(root, ActionCircle::Kind::Primary, theme::CENTER, CONTROL_Y, Glyph::Play, "Pour",
                    actions::simpleProcessToggle, CAPTION_TOP);
    }

    void update(const ViewModel &vm) override {
        char num[12];
        hero.set(fmtNum(num, sizeof(num), vm.waterTarget, 0), DEGREES);

        const float current = vm.boiler.currentTemp;
        const float target = vm.waterTarget;
        if (vm.ui.active)
            theme::setText(state, "Pouring");
        else if (target > 0.0f && current < target - READY_BAND_C)
            theme::setTextFmt(state, "Heating, now %d %s", static_cast<int>(lroundf(current)), DEGREES);
        else
            theme::setText(state, "Ready");

        pour.setGlyph(vm.ui.active ? Glyph::Stop : Glyph::Play);
        pour.setCaption(vm.ui.active ? "Stop" : "Pour");
    }

    // Temperature ok with the index at the water target; pressure idle. A target change from - / + moves the
    // index with the 200 ms ease (spec 2.5).
    void updateArcs(const ViewModel &vm, SideArcs &arcs) override {
        arcs.temperature.setMode(SideScale::Mode::Ok);
        arcs.temperature.setValue(vm.boiler.currentTemp);
        arcs.temperature.setSetpoint(vm.waterTarget > 0.0f ? vm.waterTarget : NAN, arcsPrimed);
        arcs.pressure.setMode(SideScale::Mode::Idle);
        arcs.pressure.setValue(0);
        arcs.pressure.setSetpoint(NAN);
        arcsPrimed = true;
    }

    bool swipeUpOpensMenu(const ViewModel &) const override { return true; }

  private:
    lv_obj_t *title = nullptr;
    lv_obj_t *state = nullptr;
    Numeral hero;
    ActionCircle minus, plus, pour;
    bool arcsPrimed = false; // first arcs update on this screen jumps, later target changes animate
};

} // namespace

std::unique_ptr<Screen> makeWaterScreen() { return std::unique_ptr<Screen>(new WaterScreen()); }

} // namespace anita
