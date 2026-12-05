// Fault (spec 4.15, screen-15-error.png): the controller reported an error (Controller::isErrorState()), e.g. a
// thermal runaway. The heater, pump and valve are already off and the machine is in standby (Controller.cpp
// onError); this screen says what happened and offers the restart.
//
// Functions of the old UI for a fault, all kept:
//   - the fault is shown on screen (old: "Temperature error, restart..." as system.error_label on Standby)
//   - the machine cannot be woken while faulted (old: action_on_wakeup ignored taps unless ready; here the screen
//     has no wake action at all)
//   - restarting clears it (old: power cycle; now also the Restart control, ESP.restart())
// Swipe up does not open the Menu here (spec 4: not in the list).
#include "ScreenKit.h"

namespace anita {

namespace {

// ERROR_CODE_* of lib/NanoPbComm/src/GaggiMateComm.h (screen code does not include the comms library).
constexpr int CODE_COMM_SEND = 1;
constexpr int CODE_COMM_RCV = 2;
constexpr int CODE_PROTO_ERR = 3;
constexpr int CODE_RUNAWAY = 4;

// The controller raises one code (RUNAWAY) for both a failed probe (NTC fault, stale or <= 0 reading, MAX31855
// read errors) and a real over-temperature (autotune above 125 degC, MAX_SAFE_TEMP 170 degC); the last reading
// tells them apart. A failed probe reads 0, or its last value stays put.
constexpr float TOO_HOT_FROM = 125.0f;

constexpr lv_coord_t MARK_SIZE = 36; // Alert glyph: ring r 10 of 24 -> r 15
constexpr lv_coord_t MARK_Y = 84;    // centre
constexpr lv_coord_t HEADLINE_TOP = 116;
constexpr lv_coord_t HEADLINE_W = 380; // two explicit lines, the longest ("The temperature sensor") is ~350 px
constexpr lv_coord_t BODY_TOP = 214;
constexpr lv_coord_t BODY_W = 296;     // x 92..388, three lines at most
constexpr lv_coord_t CODE_TOP = 300;
constexpr lv_coord_t RESTART_Y = 384;
constexpr lv_coord_t CAPTION_TOP = 428;

struct Fault {
    const char *headline; // always with a verb, two lines
    const char *body;     // what the machine did and what to do
};

const Fault SENSOR_LOST = {"The temperature sensor\nstopped responding",
                           "The heater is off, so nothing can overheat. Check the probe cable, then restart."};
const Fault TOO_HOT = {"The boiler got\ntoo hot", "The heater is off, so nothing can overheat. Let the machine cool "
                                                  "down, then restart."};
const Fault PRESSURE_LOST = {"The pressure sensor\nstopped responding",
                             "The pump is off. Check the pressure sensor cable, then restart."};
const Fault CONTROLLER = {"The controller lost\ntouch with the display",
                          "The heater is off. Check the cable to the machine, then restart."};
const Fault UNKNOWN = {"The machine stopped\non a fault",
                       "The heater is off. Restart the machine. If it happens again, check the web app."};

const Fault &faultFor(const ViewModel &vm) {
    const int code = vm.system.errorCode;
    if (code == CODE_RUNAWAY || vm.boiler.tempSensorFault) {
        const float t = vm.boiler.currentTemp;
        return t >= TOO_HOT_FROM ? TOO_HOT : SENSOR_LOST; // NAN compares false: sensor lost
    }
    if (vm.boiler.pressureSensorFault)
        return PRESSURE_LOST;
    if (code == CODE_COMM_SEND || code == CODE_COMM_RCV || code == CODE_PROTO_ERR)
        return CONTROLLER;
    return UNKNOWN;
}

// "Error T1" for the temperature fault (the mockup's wording), "Error P1" for pressure, "Error C1..C3" for the
// link errors, else the raw controller code.
void formatCode(const ViewModel &vm, char *buf, size_t len) {
    const int code = vm.system.errorCode;
    if (code == CODE_RUNAWAY || vm.boiler.tempSensorFault)
        snprintf(buf, len, "Error T1");
    else if (vm.boiler.pressureSensorFault)
        snprintf(buf, len, "Error P1");
    else if (code == CODE_COMM_SEND || code == CODE_COMM_RCV || code == CODE_PROTO_ERR)
        snprintf(buf, len, "Error C%d", code);
    else if (code > 0)
        snprintf(buf, len, "Error %d", code);
    else
        buf[0] = '\0';
}

class ErrorScreen : public Screen {
  public:
    void create(lv_obj_t *root, const ViewModel &) override {
        const theme::Styles &s = theme::styles();

        lv_obj_t *mark = glyphIcon(root, Glyph::Alert, MARK_SIZE, theme::RUST); // rust ring r 15 with "!"
        lv_obj_set_pos(mark, theme::CENTER - MARK_SIZE / 2, MARK_Y - MARK_SIZE / 2);

        headline = theme::label(root, &s.title, "");
        lv_label_set_long_mode(headline, LV_LABEL_LONG_WRAP);
        lv_obj_set_width(headline, HEADLINE_W);
        lv_obj_set_style_text_align(headline, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
        theme::placeCentered(headline, HEADLINE_TOP);

        body = theme::label(root, &s.label, "");
        lv_label_set_long_mode(body, LV_LABEL_LONG_WRAP);
        lv_obj_set_width(body, BODY_W);
        lv_obj_set_style_text_align(body, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
        theme::placeCentered(body, BODY_TOP);

        code = theme::label(root, &s.label, "");
        theme::placeCentered(code, CODE_TOP);

        restart.create(root, ActionCircle::Kind::Primary, theme::CENTER, RESTART_Y, Glyph::Restart, "Restart",
                       actions::restart, CAPTION_TOP);
    }

    void update(const ViewModel &vm) override {
        const Fault &fault = faultFor(vm);
        theme::setText(headline, fault.headline);
        theme::setText(body, fault.body);
        char buf[16];
        formatCode(vm, buf, sizeof(buf));
        theme::setText(code, buf);
        theme::setVisible(code, buf[0] != '\0');
        // Never offer a restart while an update is being written (AnitaUI shows Standby then; belt and braces).
        restart.setVisible(vm.system.state != SystemState::Updating);
    }

    void updateArcs(const ViewModel &, SideArcs &arcs) override {
        // Both idle; AnitaUI::applyArcs then puts the failed sensor's arc into the error state (rust dashes).
        arcs.temperature.setMode(SideScale::Mode::Idle);
        arcs.temperature.setSetpoint(NAN);
        arcs.pressure.setMode(SideScale::Mode::Idle);
        arcs.pressure.setSetpoint(NAN);
    }

  private:
    lv_obj_t *headline = nullptr;
    lv_obj_t *body = nullptr;
    lv_obj_t *code = nullptr;
    ActionCircle restart;
};

} // namespace

std::unique_ptr<Screen> makeErrorScreen() { return std::unique_ptr<Screen>(new ErrorScreen()); }

} // namespace anita
