#include "ViewModel.h"

#include <algorithm>
#include <display/models/profile.h>

namespace anita {

namespace {

constexpr float SIMPLE_PUMP_FULL_BAR = 9.0f; // a simple phase at 100 % pump is drawn as 9 bar

// The pressure a phase aims for: its pressure target, its pressure limit for flow phases, or the pump power
// mapped onto 0..9 bar for simple phases. A negative pro value (-1) keeps the previous phase's pressure, as the
// controller does.
float phasePressure(const Phase &phase, float previous) {
    if (phase.pumpIsSimple)
        return SIMPLE_PUMP_FULL_BAR * static_cast<float>(phase.pumpSimple) / 100.0f;
    return phase.pumpAdvanced.pressure < 0.0f ? previous : phase.pumpAdvanced.pressure;
}

// How long a phase ramps to its pressure (as the legacy profile chart drew it): instant transitions and flow
// phases (whose pressure is only a limit) step; the others ramp over the transition, or the whole phase when the
// transition has no duration of its own.
float rampDuration(const Phase &phase) {
    if (phase.transition.type == TransitionType::INSTANT)
        return 0.0f;
    if (!phase.pumpIsSimple && phase.pumpAdvanced.target != PumpTarget::PUMP_TARGET_PRESSURE)
        return 0.0f;
    const float ramp = phase.transition.duration > 0.0f ? phase.transition.duration : phase.duration;
    return std::max(0.0f, std::min(phase.duration, ramp));
}

void addPoint(ProfileVM &out, float t, float p) {
    const int n = out.curvePoints;
    // A flat run only needs its two ends: move the end instead of adding a collinear point.
    if (n >= 2 && out.curveP[n - 1] == p && out.curveP[n - 2] == p) {
        out.curveT[n - 1] = t;
        return;
    }
    if (n >= VM_PROFILE_CURVE_POINTS) {
        // Out of points: keep the curve ending at the right time and value.
        out.curveT[n - 1] = t;
        out.curveP[n - 1] = p;
        return;
    }
    out.curveT[n] = t;
    out.curveP[n] = p;
    out.curvePoints = n + 1;
}

} // namespace

void fillProfile(ProfileVM &out, const Profile &profile) {
    out.valid = true;
    copyText(out.id, profile.id.c_str());
    copyText(out.name, profile.label.c_str());
    copyText(out.description, profile.description.c_str());
    out.temperature = profile.temperature;
    out.durationS = profile.getTotalDuration();
    out.volumetric = profile.isVolumetric();
    out.targetWeight = out.volumetric ? profile.getTotalVolume() : 0.0f;
    out.dose = profile.dose;
    out.isPro = profile.type == "pro";
    out.utility = profile.utility;
    out.phaseCount = static_cast<int>(profile.phases.size());

    out.mainPressure = 0.0f;
    out.curvePoints = 0;
    float t = 0.0f;
    float p = 0.0f;
    addPoint(out, 0.0f, 0.0f);
    for (const Phase &phase : profile.phases) {
        const float target = phasePressure(phase, p);
        if (phase.phase == PhaseType::PHASE_TYPE_BREW)
            out.mainPressure = std::max(out.mainPressure, target);
        const float duration = std::max(0.0f, phase.duration);
        const float ramp = rampDuration(phase);
        if (ramp <= 0.0f) {
            if (target != p)
                addPoint(out, t, target); // step
        } else if (ramp < duration) {
            addPoint(out, t + ramp, target); // ramp, then hold
        }
        t += duration;
        addPoint(out, t, target);
        p = target;
    }
    if (out.mainPressure <= 0.0f)
        out.mainPressure = p;
}

} // namespace anita
