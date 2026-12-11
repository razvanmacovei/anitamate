// The grind advice (round 13, owner's Mahlkönig X64 SD: stepless, numbers 1 to 12 with four dots between two numbers,
// so a dot is 0.2 of a number; lower = finer).
//
// After a shot that ran too fast or too slow it says how far to turn the dial: the time the shot missed by, divided
// by how many seconds one dial number moves a shot, rounded to a dot (STEP) and kept within MAX_STEP. Seconds per number
// starts at a guess (DEFAULT_SPU, not a Mahlkönig figure) and is learned: when a shot of the same profile was pulled
// at another dial position, the pair gives a measured slope, which the estimate moves toward (EMA). New beans reset it.
//
// Plain C++ (no Arduino) so the native tests can run it; the history is saved as a short string in the settings.
#pragma once

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

class GrindAdvisor {
  public:
    static constexpr int HISTORY = 12;
    static constexpr float STEP = 0.2f;         // one dot on the dial
    static constexpr float DEFAULT_SPU = 10.0f; // seconds of shot time per dial number (2 s a dot): a starting guess
    static constexpr float MIN_SPU = 1.0f, MAX_SPU = 40.0f;
    static constexpr float LEARN = 0.5f;        // how far one new measurement moves the estimate
    static constexpr float MAX_STEP = 2.0f;     // never advise more than two numbers at once
    static constexpr float MIN_DIFF = 0.1f;     // dial positions closer than this teach nothing

    struct Shot {
        float grind = 0;
        float timeS = 0;
        uint32_t profile = 0;
    };

    float secondsPerUnit() const { return spu_; }
    void setSecondsPerUnit(float spu) { spu_ = clampSpu(spu); }
    int count() const { return n_; }
    const Shot &at(int i) const { return hist_[i]; } // oldest first

    // New beans: forget what was learned.
    void reset() {
        n_ = 0;
        spu_ = DEFAULT_SPU;
    }

    // A finished shot at dial position grind (> 0). Learns from the latest earlier shot of the same profile that was
    // pulled at another position, then keeps the shot.
    void record(float grind, float timeS, uint32_t profile) {
        if (!(grind > 0) || !(timeS > 0))
            return;
        for (int i = n_ - 1; i >= 0; i--) {
            const Shot &s = hist_[i];
            if (s.profile != profile || fabsf(s.grind - grind) < MIN_DIFF)
                continue;
            // finer (lower) runs longer: the slope dt/dg is negative, seconds per unit is its size
            const float measured = -(timeS - s.timeS) / (grind - s.grind);
            if (measured >= MIN_SPU && measured <= MAX_SPU)
                spu_ = clampSpu(spu_ + LEARN * (measured - spu_));
            break;
        }
        if (n_ == HISTORY) {
            memmove(hist_, hist_ + 1, sizeof(Shot) * (HISTORY - 1));
            n_--;
        }
        hist_[n_++] = {grind, timeS, profile};
    }

    // How far to turn the dial after a shot of timeS: negative = finer (lower number), 0 inside the good window
    // [lo, hi]. Aims at target (the window's middle), in dots, at least one dot, at most MAX_STEP.
    float advise(float timeS, float lo, float hi, float target) const {
        if (timeS >= lo && timeS <= hi)
            return 0;
        float d = -(target - timeS) / spu_;
        d = roundf(d / STEP) * STEP;
        if (fabsf(d) < STEP / 2)
            d = timeS < lo ? -STEP : STEP;
        return d < -MAX_STEP ? -MAX_STEP : d > MAX_STEP ? MAX_STEP : d;
    }

    // "g,t,p;g,t,p" (oldest first), at most HISTORY entries.
    void save(char *out, size_t n) const {
        size_t len = 0;
        out[0] = '\0';
        for (int i = 0; i < n_ && len + 32 < n; i++) {
            const int w = snprintf(out + len, n - len, "%s%.1f,%.1f,%lu", i ? ";" : "", static_cast<double>(hist_[i].grind),
                                   static_cast<double>(hist_[i].timeS), static_cast<unsigned long>(hist_[i].profile));
            if (w < 0)
                break;
            len += static_cast<size_t>(w);
        }
    }

    void load(const char *in) {
        n_ = 0;
        while (in != nullptr && *in != '\0' && n_ < HISTORY) {
            char *end = nullptr;
            const float g = strtof(in, &end);
            if (end == in || *end != ',')
                break;
            in = end + 1;
            const float t = strtof(in, &end);
            if (end == in || *end != ',')
                break;
            in = end + 1;
            const unsigned long p = strtoul(in, &end, 10);
            if (end == in)
                break;
            hist_[n_++] = {g, t, static_cast<uint32_t>(p)};
            in = *end == ';' ? end + 1 : end;
        }
    }

    // A small stable id for a profile id string (FNV-1a), to tell the profiles apart in the history.
    static uint32_t profileKey(const char *id) {
        uint32_t h = 2166136261u;
        for (; id != nullptr && *id != '\0'; id++)
            h = (h ^ static_cast<uint8_t>(*id)) * 16777619u;
        return h;
    }

  private:
    static float clampSpu(float v) { return !(v > MIN_SPU) ? MIN_SPU : v > MAX_SPU ? MAX_SPU : v; }

    Shot hist_[HISTORY];
    int n_ = 0;
    float spu_ = DEFAULT_SPU;
};
