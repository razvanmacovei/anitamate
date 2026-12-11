#include "ViewModel.h"

#include <algorithm>
#include <display/models/profile.h>

namespace anita {

namespace {

constexpr float SIMPLE_PUMP_FULL_BAR = 9.5f; // a simple phase at 100 % pump: about what the Anita's pump makes
constexpr float FLOW_PHASE_BAR = 2.0f;       // a flow phase with no pressure limit or exit pressure
constexpr float PREINFUSION_MAX_S = 6.0f, BREW_MAX_S = 10.0f, SHOT_S = 30.0f, LAST_MIN_S = 8.0f;

// The pressure a phase settles at: its pressure target; for a flow phase its pressure limit, else the pressure it
// exits on, else FLOW_PHASE_BAR; a simple phase's pump power mapped onto 0..9.5 bar. A negative pro value (-1) keeps
// the previous phase's pressure, as the controller does.
float phasePressure(const Phase &phase, float previous) {
    if (phase.pumpIsSimple)
        return SIMPLE_PUMP_FULL_BAR * static_cast<float>(phase.pumpSimple) / 100.0f;
    const float p = phase.pumpAdvanced.pressure;
    if (p < 0.0f)
        return previous;
    if (phase.pumpAdvanced.target == PumpTarget::PUMP_TARGET_PRESSURE || p > 0.0f)
        return p;
    if (phase.pumpAdvanced.flow <= 0.0f)
        return 0.0f;
    for (const Target &t : phase.targets)
        if (t.type == TargetType::TARGET_TYPE_PRESSURE && t.operator_ == TargetOperator::GTE)
            return t.value;
    return FLOW_PHASE_BAR;
}

// A phase's share of the drawn time: phases end on targets, so their durations are only maximums.
float drawnDuration(const Phase &phase, bool last, float before) {
    const float d = std::max(0.0f, phase.duration);
    if (last)
        return std::min(d > 0.0f ? d : SHOT_S, std::max(LAST_MIN_S, SHOT_S - before));
    return std::min(d, phase.phase == PhaseType::PHASE_TYPE_PREINFUSION ? PREINFUSION_MAX_S : BREW_MAX_S);
}

// How long a phase ramps to its pressure: 0 for an instant step; else the transition's own length, or the whole phase
// (its full, undrawn duration) when the transition has none. It can be longer than the drawn duration: a 50 s decline
// cut to 9 s is drawn only as far as it gets in 9 s.
float rampDuration(const Phase &phase) {
    if (phase.transition.type == TransitionType::INSTANT)
        return 0.0f;
    return std::max(0.0f, phase.transition.duration > 0.0f ? phase.transition.duration : phase.duration);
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
    out.peakP = 0.0f;
    out.peakT = 0.0f;
    float t = 0.0f;
    float p = 0.0f;
    addPoint(out, 0.0f, 0.0f);
    const size_t n = profile.phases.size();
    for (size_t i = 0; i < n; i++) {
        const Phase &phase = profile.phases[i];
        const float target = phasePressure(phase, p);
        if (phase.phase == PhaseType::PHASE_TYPE_BREW)
            out.mainPressure = std::max(out.mainPressure, target);
        const float duration = drawnDuration(phase, i + 1 == n, t);
        const float ramp = rampDuration(phase);
        // where the phase is when the drawing leaves it: at its target, or part way along a ramp longer than that
        const float end = ramp > duration && duration > 0.0f ? p + (target - p) * duration / ramp : target;
        if (ramp <= 0.0f) {
            if (target != p)
                addPoint(out, t, target); // step
        } else if (ramp < duration) {
            addPoint(out, t + ramp, target); // ramp, then hold
        }
        const float top = std::max(p, end);
        if (top > out.peakP + 0.05f) {
            out.peakP = top;
            out.peakT = top == p ? t : t + std::min(ramp, duration);
        }
        t += duration;
        addPoint(out, t, end);
        p = end;
    }
    out.expectedS = t;
    if (out.mainPressure <= 0.0f)
        out.mainPressure = p;
}

} // namespace anita
