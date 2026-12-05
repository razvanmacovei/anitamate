#include "ShotRecorder.h"

#include <algorithm>
#include <cstdlib>
#include <esp32-hal-psram.h>

namespace anita {

ShotRecorder::~ShotRecorder() { free(samples_); }

void ShotRecorder::reset(float profileTimeS, float targetWeight) {
    if (samples_ == nullptr)
        samples_ = static_cast<ShotSample *>(ps_malloc(CAPACITY * sizeof(ShotSample)));
    count_ = 0;
    profileTimeS_ = profileTimeS;
    targetWeight_ = targetWeight;
    maxPressure_ = 0;
    flowSum_ = 0;
    flowSamples_ = 0;
    phasePending = false;
    lastSample = 0;
    generation_++;
}

void ShotRecorder::add(float pressure, float flow, float weight, bool phaseStart) {
    if (samples_ == nullptr)
        reset(profileTimeS_, targetWeight_);
    if (samples_ == nullptr || count_ >= CAPACITY)
        return; // the chart shows the first 2 min; longer shots stop growing
    samples_[count_++] = {pressure, flow, weight, phaseStart};
    maxPressure_ = std::max(maxPressure_, pressure);
    flowSum_ += flow;
    flowSamples_++;
    generation_++;
}

} // namespace anita
