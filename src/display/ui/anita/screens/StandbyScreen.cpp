// Standby (spec 4.1, screen-01-standby.png) and the system states (spec 4.15, screen-16-updating.png).
//
// Functions of the old EEZ StandbyScreen, all kept:
//   - tap anywhere wakes the machine (action_on_wakeup: Brew screen + MODE_BREW, only when connected and ready)
//   - clock (system.time), hidden when there is no time
//   - system.error_label while the system is not ready (now reworded, with a second line and a progress ruler)
//   - Wi-Fi / update status glyphs (now only when something needs attention: no Wi-Fi, update available)
//   - logo
// Dimming to the standby brightness is done by AnitaUI (backlight only, nothing on screen changes).
#include "ScreenKit.h"
#include "SystemStateText.h"

namespace anita {

namespace {

// Text box tops. The digit fonts have a tighter line box than the mockups' CSS line box, so the hero top sits
// 14 px lower than the CSS value to put the glyphs where the mockups draw them (132 -> 146, 118 -> 132).
constexpr lv_coord_t CLOCK_TOP = 146;        // standby: glyphs at about y 148..228
constexpr lv_coord_t CLOCK_TOP_SYSTEM = 132; // system states: the clock moves up to make room for the ruler
constexpr lv_coord_t STATE_TOP = 262;
constexpr lv_coord_t STATE_TOP_SYSTEM = 246;
constexpr lv_coord_t RULER_X1 = 140;
constexpr lv_coord_t RULER_X2 = 340;
constexpr lv_coord_t RULER_Y = 298;
constexpr lv_coord_t DETAIL_TOP = 330;
constexpr lv_coord_t LOGO_Y = 396;       // small logo at the bottom, d 44
constexpr lv_coord_t LOGO_D = 44;
constexpr lv_coord_t LOGO_CENTER_Y = 190; // no clock: the logo takes the hero's place, d 64
constexpr lv_coord_t LOGO_CENTER_D = 64;
constexpr lv_coord_t STATE_MAX_W = 380;   // the content circle is about 390 px wide at the state line
constexpr lv_coord_t DETAIL_MAX_W = 340;

// The state line while the system is ready: calm when the heater is off (MODE_STANDBY has no target), else
// how far the boiler is from its target.
const char *readyLine(const BoilerVM &b, char *buf, size_t len) {
    if (b.targetTemp <= 0.0f)
        return "";
    if (b.temperatureStable)
        return "Ready";
    const float margin = b.targetTemp * 0.02f > 2.0f ? b.targetTemp * 0.02f : 2.0f; // WarningManager's band
    if (b.currentTemp >= b.targetTemp - margin)
        return "Almost ready";
    if (b.heatEtaS <= 0)
        return "Warming up";
    if (b.heatEtaS < 60)
        return "Warming up, ready in under a minute";
    snprintf(buf, len, "Warming up, ready in about %d min", (b.heatEtaS + 59) / 60);
    return buf;
}

class StandbyScreen : public Screen {
  public:
    void create(lv_obj_t *root, const ViewModel &) override {
        const theme::Styles &s = theme::styles();
        onClick(root, actions::wakeup); // touch anywhere wakes the machine (no-op unless connected and ready)

        slot.create(root); // no tap action: a tap on the slot wakes the machine like anywhere else
        clock.create(root, &s.hero, &s.unit, theme::CENTER, CLOCK_TOP);

        state = theme::label(root, &s.state, "", STATE_MAX_W);
        theme::placeCentered(state, STATE_TOP);

        ruler.create(root, RULER_X1, RULER_X2, RULER_Y);
        ruler.setTicks(true);
        ruler.setTargetEnd(true);
        ruler.setPhaseMark(-1.0f);
        ruler.setProgress(0.0f);
        ruler.setVisible(false);

        detail = theme::label(root, &s.label, "", DETAIL_MAX_W);
        theme::placeCentered(detail, DETAIL_TOP);
        theme::setVisible(detail, false);

        logo = createLogo(root, theme::CENTER, LOGO_Y, LOGO_D);
        logoCenter = createLogo(root, theme::CENTER, LOGO_CENTER_Y, LOGO_CENTER_D);
        theme::setVisible(logoCenter, false);
    }

    void update(const ViewModel &vm) override {
        char buf[48];
        const bool system = vm.system.state != SystemState::Ready;
        const bool hasTime = vm.system.time[0] != '\0';

        SystemStateText st;
        const char *line = "";
        if (system) {
            st = systemStateText(vm.system, buf, sizeof(buf));
            line = st.line;
        } else {
            line = readyLine(vm.boiler, buf, sizeof(buf));
        }

        applyLayout(system);

        if (hasTime)
            clock.set(vm.system.time, vm.system.timeSuffix);
        clock.setVisible(hasTime);

        theme::setText(state, line);
        theme::setVisible(state, line[0] != '\0');

        theme::setText(detail, st.detail);
        theme::setVisible(detail, system && st.detail[0] != '\0');

        const bool showRuler = system && st.progress >= 0.0f;
        if (showRuler)
            ruler.setProgress(st.progress);
        ruler.setVisible(showRuler);

        // System states drop the bottom logo (screen-16); without a clock the logo moves to the centre.
        theme::setVisible(logo, !system && hasTime);
        theme::setVisible(logoCenter, !hasTime);

        slot.update(vm, true);
    }

    // A swipe anywhere wakes the machine like a tap (the whole screen is the wake control).
    bool clickThroughGestures() const override { return true; }

    void updateArcs(const ViewModel &vm, SideArcs &arcs) override {
        // Temperature ok; the index only when the boiler has a target (none in MODE_STANDBY). Pressure idle.
        // AnitaUI makes both idle while the controller is offline or updating.
        arcs.temperature.setMode(SideScale::Mode::Ok);
        arcs.temperature.setValue(vm.boiler.currentTemp);
        arcs.temperature.setSetpoint(vm.boiler.targetTemp > 0.0f ? vm.boiler.targetTemp : NAN);
        arcs.pressure.setMode(SideScale::Mode::Idle);
        arcs.pressure.setValue(0.0f);
        arcs.pressure.setSetpoint(NAN);
    }

  private:
    // Moves the clock and the state line between the standby and the system-state layout, only on a change.
    void applyLayout(bool system) {
        const int8_t mode = system ? 1 : 0;
        if (mode == layout)
            return;
        layout = mode;
        clock.setPos(theme::CENTER, system ? CLOCK_TOP_SYSTEM : CLOCK_TOP);
        theme::placeCentered(state, system ? STATE_TOP_SYSTEM : STATE_TOP);
    }

    StatusSlot slot;
    Numeral clock;
    lv_obj_t *state = nullptr;
    lv_obj_t *detail = nullptr;
    Ruler ruler;
    lv_obj_t *logo = nullptr;
    lv_obj_t *logoCenter = nullptr;
    int8_t layout = 0; // 0 standby, 1 system state (create() places everything for standby)
};

} // namespace

std::unique_ptr<Screen> makeStandbyScreen() { return std::unique_ptr<Screen>(new StandbyScreen()); }

} // namespace anita
