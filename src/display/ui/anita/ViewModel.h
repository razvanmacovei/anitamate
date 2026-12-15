// Plain snapshot of everything the panel shows, filled from the Controller once per render by AnitaUI
// (AnitaUI::fillViewModel) and read by the screens. Screens never talk to the Controller to read state; they
// only call actions (Actions.h) to change it. The simulator builds ViewModels by hand for screenshots.
#pragma once

#include <cmath>
#include <cstdint>
#include <cstring>
#include <lvgl.h>

struct Profile;

namespace anita {

constexpr int VM_PROFILE_CURVE_POINTS = 24;

// Copies a C string into a fixed buffer (always terminated).
template <size_t N> inline void copyText(char (&dst)[N], const char *src) {
    if (src == nullptr) {
        dst[0] = '\0';
        return;
    }
    strncpy(dst, src, N - 1);
    dst[N - 1] = '\0';
}

// Mirrors Controller's SystemState (Controller.h) without pulling the Controller into screen code.
enum class SystemState : uint8_t { Starting, WaitingController, Ready, Updating, Autotuning, ProtocolMismatch, Error };

// One warning of WarningManager, as shown in the status slot and the brew confirm overlay.
enum class Warning : uint8_t { Water, Flush, Switch, ScaleConnected, ScaleBattery, Temperature, Clean, Count };

struct WarningsVM {
    bool warn[static_cast<int>(Warning::Count)] = {};  // shown in roast
    bool error[static_cast<int>(Warning::Count)] = {}; // shown in rust (also asks for confirmation)
    bool any() const {
        for (int i = 0; i < static_cast<int>(Warning::Count); i++)
            if (warn[i] || error[i])
                return true;
        return false;
    }
    bool active(Warning w) const { return warn[static_cast<int>(w)] || error[static_cast<int>(w)]; }
    bool isError(Warning w) const { return error[static_cast<int>(w)]; }
};

struct SystemVM {
    SystemState state = SystemState::Starting;
    int errorCode = 0;          // Controller::getError() (ERROR_CODE_* in GaggiMateComm.h), 0 = none
    char errorLabel[64] = "";   // Controller::getSystemStateMessage(), empty when ready
    int mode = 0;               // MODE_* (constants.h)
    bool controllerConnected = false;
    bool wifi = false;          // station connected (not AP)
    bool apActive = false;
    bool updateAvailable = false;
    int otaProgress = -1;       // 0..100 while updating, -1 unknown
    bool dualBoiler = false;
    bool grindAvailable = false;
    bool pressureAvailable = false;
    bool volumetricAvailable = false; // a weight is there: a scale, or (nightly) the flow estimate
    bool scaleConnected = false;      // a real scale (BLE, hardware) is healthy
    bool scaleAvailable = false;      // scale line shown (healthy scale, or Smart Dose active on Brew)
    bool setupDone = true;
    bool clock24h = true;
    bool rotated = false;        // "Rotate screen 180°"
    int brightness = 16;         // main brightness, 1..16
    bool alwaysOn = true;        // the always-on clock (standby brightness above 0)
    int standbyTimeoutMs = 0;    // the machine turns off after this long idle, 0 never
    char time[8] = "";          // "7:42" without leading zero, empty when there is no time
    char timeSuffix[4] = "";    // "AM" / "PM" in 12 h mode
    char date[16] = "";         // "Sun 6 Dec", empty when there is no time
    char ip[20] = "";
    char network[40] = "";      // SSID, "AnitaMate" in AP mode, "Disconnected"
    char hostname[48] = "";     // "anitamate.local"
    char qrContent[192] = "";   // Info / Welcome QR: WIFI: join string in AP mode (63-char password escaped), else http://ip/
    char displayVersion[24] = "";
    char controllerVersion[24] = "";
};

struct BoilerVM {
    float currentTemp = 0;     // brew boiler (steam boiler on the Steam screen of a dual boiler)
    float targetTemp = 0;
    float currentPressure = 0; // bar
    float targetPressure = 0;  // bar, the running phase target (0 when idle)
    float currentFlow = 0;     // pump flow, g/s
    bool temperatureStable = false;
    int heatEtaS = -1;         // seconds until the target is reached at the current heating rate, -1 unknown
    bool tempSensorFault = false;     // runaway / probe lost: left arc in the error state
    bool pressureSensorFault = false; // right arc in the error state
};

struct ProfileVM {
    bool valid = false;
    char id[40] = "";
    char name[48] = "";
    char description[96] = "";
    float temperature = 0;  // °C
    float durationS = 0;    // total of all phase durations
    float targetWeight = 0; // g, 0 when not volumetric
    float dose = 0;         // g in, 0 unknown
    float mainPressure = 0; // highest brew-phase pressure target (bar), for the Brew pressure index
    bool volumetric = false;
    bool isPro = false;
    bool utility = false;
    bool hasImage = false;  // an SD card image exists
    bool dirty = false;     // selected profile only: adjusted and not saved
    int phaseCount = 0;     // number of phases (steps)
    // Round 13: the profile's pressure over a typical shot (seconds, bar), drawn on Brew and under the shot. Phases end
    // on targets, so their durations are maximums: preinfusion phases count at most 6 s, brew phases 10 s, and the last
    // phase fills up to 30 s (at least 8). expectedS is that span: the time the shot is judged by (Fast, Good, Slow).
    int curvePoints = 0;
    float expectedS = 0;
    float peakP = 0, peakT = 0;
    float curveT[VM_PROFILE_CURVE_POINTS] = {};
    float curveP[VM_PROFILE_CURVE_POINTS] = {};
};

struct BrewVM {
    bool valid = false;     // a brew process (running or last) exists
    bool active = false;    // pump running
    bool complete = false;  // finished by its targets (is_complete)
    bool endedOnWeight = false; // finished on a weight or ratio target (round 13: only these teach the grind)
    bool isUtility = false; // flush, backflush, descale: not a coffee shot
    char phaseName[32] = "";
    bool phaseIsBrew = true; // false = pre-infusion
    int phaseIndex = 0;      // 0-based index of the running phase
    int phaseCount = 0;
    float phaseTargetPressure = 0; // bar
    float phaseStartFraction = -1; // where the running phase started on the ruler (0..1), -1 none
    uint32_t elapsedMs = 0;
    bool volumetric = false; // stops by weight
    float currentWeight = 0; // g (current_volume)
    float targetWeight = 0;  // g
    float targetTimeS = 0;   // total profile duration
    float progress = 0;      // 0..1: weight / target, or elapsed / total time
    float dose = 0;          // g in, 0 unknown
    float temperature = 0;   // brew temperature
    float shotMaxPressure = 0;
    float shotAvgFlow = 0;
};

struct UiVM {
    bool brewAdjust = false;          // Brew screen in adjust mode
    bool brewConfirmVisible = false;  // "Brew anyway?" overlay
    bool active = false;              // process running (steam heater / water valve on dual boilers)
    bool steamActive = false;         // dual boiler steam heater on
    bool grindActive = false;
    bool grindVolumetric = false;     // grind stops by weight
    bool brewVolumetric = false;      // brew stops by weight (settings.isVolumetricTarget && scale)
    bool chartMode = false;           // Status shows the chart (setting + pressure sensor + not a utility shot)
    bool profileDetailsVisible = false; // picker shows the SD image instead of the curve
    bool hasPrevProfile = false;
    bool hasNextProfile = false;
    bool swipeHint = false;           // first-run "Swipe up for the menu" caption on Brew
};

struct ScaleVM {
    float weight = 0;        // g, live (Smart Dose weight while dosing on Brew)
    int doseState = 0;       // Smart Dose: 0 hidden, 1 cup, 2 manual (hand), 3 portafilter
    bool doseAvailable = false;
    bool doseWaiting = false; // was the blinking icon: "Place the cup on the scale"
};

struct GrindVM {
    float targetWeight = 18.0f; // g
    int targetTimeMs = 15000;
};

// UI-only state of the v3 design (docs/design/v2/spec.md v3.3 and v3.4) that the Controller does not hold: the
// transient top line, the last shot, resting, the woken clock, the ready moment. AnitaUI keeps it; the simulator
// sets it by hand for screenshots.
struct LocalVM {
    char message[48] = "";      // transient top line ("Ready at 93°", "Saved"), empty = none
    bool lastValid = false;     // the last shot, on the ready screen's top line
    float lastTimeS = 0;
    float lastWeight = 0;
    uint8_t lastZone = 1;       // 0 fast, 1 in the window, 2 slow
    float lastDripS = 0;        // the last shot: first drops in the cup to its end (0 = no scale)
    bool resting = false;       // 5 min untouched on the ready brew screen
    bool awake = true;          // the woken clock (false: the always-on clock)
    uint32_t readyAgeMs = 100000; // since the ready moment (hero, line and disc fade in)
    uint32_t doneAgeMs = 100000;  // since the shot ended (the disc waits 1.5 s)
    float dipFrom = NAN;        // boiler temperature where it bottomed out after a shot (bud reopens from there)
    float holdK = 0;            // hold anywhere to turn off (round 13): the ring, 0..1 (set by hand in the simulator)
    bool scaleSearching = false; // a scale search was asked for and nothing is connected yet
    bool wifiSearching = false;  // a reconnect was asked for
    int8_t scaleBattery = -1;    // %, -1 unknown
    bool chart = false;          // the shot chart page instead of the bloom
    int adjustField = 2;         // Adjust: 0 temp, 1 dose, 2 yield (or time without a scale)
    bool tareFlash = false;      // "0.0 g" for 1.4 s after a tare
};

struct ViewModel {
    SystemVM system;
    BoilerVM boiler;
    WarningsVM warnings;
    UiVM ui;
    ScaleVM scale;
    GrindVM grind;
    BrewVM brew;
    ProfileVM selected;     // the selected (loaded) profile, with dirty flag
    ProfileVM preview;      // the profile shown in the picker
    char previousName[48] = ""; // picker neighbours, empty at the ends
    char nextName[48] = "";
    float steamTarget = 0;  // °C (Steam screen)
    float waterTarget = 0;  // °C (Water screen)
    const lv_img_dsc_t *previewImage = nullptr; // SD image of the previewed profile once loaded, else null
    LocalVM local;
};

// ---- Derived machine state (spec v3.3): the ready band is 1.5 degC either side of the mode's target ----
constexpr float READY_BAND = 1.5f;
inline bool heaterOn(const ViewModel &vm) { return vm.system.mode != 0; } // MODE_STANDBY = 0: the machine is off
inline float setTarget(const ViewModel &vm) { return vm.boiler.targetTemp; }
inline bool warming(const ViewModel &vm) { return heaterOn(vm) && vm.boiler.currentTemp < setTarget(vm) - READY_BAND; }
inline bool cooling(const ViewModel &vm) { return heaterOn(vm) && vm.boiler.currentTemp > setTarget(vm) + READY_BAND; }
// The time a coffee shot is judged by (Fast, Good, Slow). A shot that ends on weight: the profile's typical time
// (ProfileVM::expectedS), since its phases' durations are only maximums. Any other (time, no scale): the profile's own
// total time, which it runs by design.
inline float judgedTimeS(const ViewModel &vm) {
    if (vm.brew.volumetric && vm.selected.expectedS > 0)
        return vm.selected.expectedS;
    return vm.brew.targetTimeS > 0 ? vm.brew.targetTimeS : 30;
}
inline bool readyNow(const ViewModel &vm) { return heaterOn(vm) && !warming(vm) && !cooling(vm); }

// Fills a ProfileVM from a profile (name, figures and the picker curve).
void fillProfile(ProfileVM &out, const Profile &profile);

} // namespace anita
