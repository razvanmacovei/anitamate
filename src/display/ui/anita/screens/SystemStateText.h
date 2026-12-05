// Wording of the system states (spec 4.15, screen-16-updating.png), shared by Standby and Welcome. The old UI
// showed Controller::getSystemStateMessage() verbatim ("Waiting for controller..."); the panel now says what is
// happening and what to do, in sentence case, without ellipses.
#pragma once

#include "../ViewModel.h"
#include <cstdio>
#include <cstring>

namespace anita {

struct SystemStateText {
    const char *line = "";   // state line (`state` style); "" when the system is ready
    const char *detail = ""; // second line (`label` style); "" for none
    float progress = -1.0f;  // ruler fill 0..1; < 0 = no ruler
};

// buf receives formatted lines (the update percentage) and must outlive the returned pointers.
inline SystemStateText systemStateText(const SystemVM &s, char *buf, size_t len) {
    SystemStateText t;
    switch (s.state) {
    case SystemState::Starting:
        t.line = "Starting up";
        break;
    case SystemState::WaitingController:
        t.line = "Waiting for the controller";
        t.detail = "Check the cable to the machine";
        break;
    case SystemState::ProtocolMismatch:
        // getSystemStateMessage() names the side that is behind: "Version mismatch, update display|controller".
        t.line = "The versions do not match";
        if (strstr(s.errorLabel, "update display") != nullptr)
            t.detail = "Update the display from the web app";
        else if (strstr(s.errorLabel, "update controller") != nullptr)
            t.detail = "Update the controller from the web app";
        else
            t.detail = "Update both from the web app";
        break;
    case SystemState::Updating:
        // The OTA can flash the display, the controller or both, so the line does not name one.
        if (s.otaProgress >= 0) {
            const int pct = s.otaProgress > 100 ? 100 : s.otaProgress;
            snprintf(buf, len, "Updating AnitaMate, %d%%", pct);
            t.line = buf;
            t.progress = static_cast<float>(pct) / 100.0f;
        } else {
            t.line = "Updating AnitaMate";
        }
        t.detail = "Keep the machine on";
        break;
    case SystemState::Autotuning:
        t.line = "Tuning the heater";
        t.detail = "This takes several minutes";
        break;
    case SystemState::Error:
        // Normally the Error screen shows the fault; this covers the frame before the switch.
        t.line = "The machine stopped on a fault";
        t.detail = "Restart the machine";
        break;
    case SystemState::Ready:
    default:
        break;
    }
    return t;
}

} // namespace anita
