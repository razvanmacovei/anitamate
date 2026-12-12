#pragma once
#ifndef SYSTEM_PROFILES_H
#define SYSTEM_PROFILES_H
#include <display/models/profile.h>

// Seeds for the system profiles; only written when missing, so user edits are kept.

inline Phase systemPhase(const char *name, PhaseType type, int valve, float duration, int pump, float pumpedTarget = 0.0f) {
    Phase phase{};
    phase.name = name;
    phase.phase = type;
    phase.valve = valve;
    phase.duration = duration;
    phase.pumpIsSimple = true;
    phase.pumpSimple = pump;
    phase.transition.type = TransitionType::INSTANT;
    if (pumpedTarget > 0.0f)
        phase.targets.push_back(Target{TargetType::TARGET_TYPE_PUMPED, TargetOperator::GTE, pumpedTarget});
    return phase;
}

// The care profiles follow Lukas Lutsch's Anita procedures (github.com/lukaslutsch/gaggimate, Maintenance.cpp), which
// follow Lelit's manual and Puly's instructions. A running profile cannot wait for a tap, so the steps between are
// timed pauses named after what to do ("Close the steam knob"); every phase stays under the 300 s brew safety limit.

// Backflush (Lelit manual p. 13, Puly Caff): blank portafilter with 3 to 5 g of Puly Caff, 5 rounds of 10 s pumping
// and 10 s rest; a minute to rinse the portafilter and lock it back in; 5 rounds with clean water; then the open
// group is rinsed for 10 s.
inline Profile makeBackflushProfile(const char *id) {
    Profile profile{};
    profile.id = id;
    profile.label = "[Utility] Backflush";
    profile.description = "Blank portafilter with a teaspoon of Puly Caff locked in. Follow the step names on the screen.";
    profile.type = "standard";
    profile.utility = true;
    profile.temperature = 93;
    auto rounds = [&profile](const char *on, const char *off) {
        for (int i = 0; i < 5; i++) {
            profile.phases.push_back(systemPhase(on, PhaseType::PHASE_TYPE_BREW, 1, 10.0f, 100));
            profile.phases.push_back(systemPhase(off, PhaseType::PHASE_TYPE_BREW, 0, 10.0f, 0));
        }
    };
    rounds("Puly Caff: pump", "Puly Caff: rest");
    profile.phases.push_back(systemPhase("Rinse portafilter, lock it in", PhaseType::PHASE_TYPE_BREW, 0, 60.0f, 0));
    rounds("Clean water: pump", "Clean water: rest");
    profile.phases.push_back(systemPhase("Take the portafilter out", PhaseType::PHASE_TYPE_BREW, 0, 30.0f, 0));
    profile.phases.push_back(systemPhase("Rinse the group", PhaseType::PHASE_TYPE_BREW, 1, 10.0f, 100));
    return profile;
}

// Descale (Lelit publishes no steps for the Anita; this is Lelit's HX routine with a single-boiler soak and Puly's
// rinse): 1.5 l of Puly Descaler in the tank, filter out, portafilter out, jugs under the wand and the group, the steam
// knob open. 400 ml through the wand and 400 ml through the group (a minute's pump rest halfway), a 10 minute soak,
// 200 ml more each, then the tank rinsed and refilled and 600 ml through the wand and 900 ml through the group.
inline Profile makeDescalingProfile(const char *id) {
    Profile profile{};
    profile.id = id;
    profile.label = "[Utility] Descale";
    profile.description = "1.5 l of descaler in the tank, filter and portafilter out, jugs under the wand and the group, "
                          "steam knob open. Follow the step names on the screen.";
    profile.type = "pro";
    profile.utility = true;
    profile.temperature = 93; // Lelit: descale with the machine hot
    auto pump = [&profile](const char *name, int valve, float ml) {
        profile.phases.push_back(systemPhase(name, PhaseType::PHASE_TYPE_BREW, valve, 60.0f, 100, ml));
    };
    auto pause = [&profile](const char *name, float seconds) {
        profile.phases.push_back(systemPhase(name, PhaseType::PHASE_TYPE_PREINFUSION, 0, seconds, 0));
    };
    pump("Wand: 200 ml descaler", 0, 200.0f);
    pause("Pump rest", 60.0f);
    pump("Wand: 200 ml descaler", 0, 200.0f);
    pause("Close the steam knob", 30.0f);
    pump("Group: 200 ml descaler", 1, 200.0f);
    pause("Pump rest", 60.0f);
    pump("Group: 200 ml descaler", 1, 200.0f);
    pause("Soak 1 of 3", 200.0f);
    pause("Soak 2 of 3", 200.0f);
    pause("Soak 3 of 3", 200.0f);
    pause("Open the steam knob", 30.0f);
    pump("Wand: 200 ml descaler", 0, 200.0f);
    pause("Close the steam knob", 30.0f);
    pump("Group: 200 ml descaler", 1, 200.0f);
    pause("Rinse tank, fill fresh water", 240.0f);
    pause("Open the steam knob", 30.0f);
    for (int i = 0; i < 3; i++) {
        pump("Wand: rinse 200 ml", 0, 200.0f);
        pause("Pump rest", 60.0f);
    }
    pause("Close the steam knob", 30.0f);
    for (int i = 0; i < 3; i++) {
        pump("Group: rinse 300 ml", 1, 300.0f);
        if (i < 2)
            pause("Pump rest", 60.0f);
    }
    return profile;
}

#endif // SYSTEM_PROFILES_H
