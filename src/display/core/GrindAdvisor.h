// The grind advice (owner's Mahlkönig X64 SD: stepless, numbers 1 to 12 with four dots between two numbers, so five
// steps of one dot make a number; lower = finer).
//
// After a shot that ran fast or slow it says roughly how far to turn the dial, as a range of dots ("Finer: 2-3 dots"),
// or of numbers once it is a whole number or more. No dial position is kept: the advice is relative to wherever the
// dial is. The time the shot missed its target by, divided by SECONDS_PER_DOT (a starting guess, not a Mahlkönig
// figure: about 10 s of shot time per dial number), gives the distance.
//
// Plain C++ (no Arduino) so the native tests can run it.
#pragma once

#include <cmath>
#include <cstddef>
#include <cstdio>

namespace grind {

constexpr float SECONDS_PER_DOT = 2.0f;    // shot time one dot of the dial moves (a guess: 10 s a number)
constexpr int DOTS_PER_NUMBER = 5;         // four dots between two numbers: five steps
constexpr int MAX_NUMBERS = 2;             // never advise more than two numbers at once
constexpr float FAST = 0.85f, SLOW = 1.1f; // the Good window around the target time, as the Done verdict

struct Advice {
    int dir = 0; // -1 finer, +1 coarser, 0 keep the grind
    int lo = 0, hi = 0;
    bool numbers = false; // lo..hi are dial numbers, not dots
};

// timeS: how long the shot ran; targetS: the time it should have run.
inline Advice advise(float timeS, float targetS) {
    Advice a;
    if (!(targetS > 0) || !(timeS > 0) || (timeS >= FAST * targetS && timeS <= SLOW * targetS))
        return a;
    a.dir = timeS < targetS ? -1 : 1;
    const float dots = std::fabs(timeS - targetS) / SECONDS_PER_DOT;
    if (dots < 1) { // just outside the window: one dot
        a.lo = a.hi = 1;
    } else if (dots < DOTS_PER_NUMBER) {
        a.lo = static_cast<int>(dots);
        a.hi = a.lo + 1;
        if (a.hi >= DOTS_PER_NUMBER) { // 4 to 5 dots stays in dots: "3-4 dots"
            a.hi = DOTS_PER_NUMBER - 1;
            a.lo = a.hi - 1;
        }
    } else {
        a.numbers = true;
        const int n = static_cast<int>(dots / DOTS_PER_NUMBER);
        a.lo = n < MAX_NUMBERS ? n : MAX_NUMBERS;
        a.hi = a.lo < MAX_NUMBERS ? a.lo + 1 : MAX_NUMBERS;
    }
    return a;
}

// "Finer: 2-3 dots", "Coarser: 1 dot", "Finer: 1-2 numbers", "Finer: 2 numbers", "Keep the grind".
inline void text(const Advice &a, char *out, size_t n) {
    if (a.dir == 0) {
        snprintf(out, n, "Keep the grind");
        return;
    }
    const char *dir = a.dir < 0 ? "Finer" : "Coarser";
    const char *unit = a.numbers ? (a.hi == 1 ? "number" : "numbers") : (a.hi == 1 ? "dot" : "dots");
    if (a.lo == a.hi)
        snprintf(out, n, "%s: %d %s", dir, a.hi, unit);
    else
        snprintf(out, n, "%s: %d-%d %s", dir, a.lo, a.hi, unit);
}

} // namespace grind
