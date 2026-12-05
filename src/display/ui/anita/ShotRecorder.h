// Samples the running shot for the chart mode of the Status screen (spec 4.8). Owned by AnitaUI so the
// history survives screen changes; fed by AnitaUI::updateShotRecorder() every render (250 ms cadence), or by
// hand in the simulator preview.
#pragma once

#include <cmath>
#include <cstdint>

namespace anita {

struct ShotSample {
    float pressure; // bar
    float flow;     // g/s
    float weight;   // g, NAN without a scale
    bool phaseStart;
};

class ShotRecorder {
  public:
    static constexpr int CAPACITY = 480;          // 2 min at 4 Hz
    static constexpr uint32_t INTERVAL_MS = 250;  // one sample per 250 ms

    ~ShotRecorder();

    // Starts a new shot. profileTimeS sets the minimum x span, targetWeight (0 = unknown) the weight scale.
    void reset(float profileTimeS, float targetWeight);
    void add(float pressure, float flow, float weight, bool phaseStart);

    int count() const { return count_; }
    const ShotSample &at(int i) const { return samples_[i]; }
    uint32_t generation() const { return generation_; } // changes on every add / reset
    float profileTimeS() const { return profileTimeS_; }
    float targetWeight() const { return targetWeight_; }
    float maxPressure() const { return maxPressure_; }
    float avgFlow() const { return flowSamples_ > 0 ? flowSum_ / flowSamples_ : 0.0f; }

    // Bookkeeping used by AnitaUI to follow the running process.
    unsigned long processStarted = 0;
    unsigned long lastSample = 0;
    unsigned int phaseIndex = 0;
    bool phasePending = false;

  private:
    ShotSample *samples_ = nullptr; // PSRAM
    int count_ = 0;
    uint32_t generation_ = 0;
    float profileTimeS_ = 0;
    float targetWeight_ = 0;
    float maxPressure_ = 0;
    float flowSum_ = 0;
    int flowSamples_ = 0;
};

} // namespace anita
