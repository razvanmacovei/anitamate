// Temporary animation benchmark (env:display-anim-bench, -DANITA_ANIM_BENCH): the interface between
// AnimBench.cpp and the three v2 brewing animations (docs/design/v2). Not compiled into env:display.
#pragma once
#ifdef ANITA_ANIM_BENCH

#include <lvgl.h>
#include <stdint.h>

namespace anita::bench {

// One moment of the simulated shot (a 30 s, 0 to 36 g Classic 9 bar shot, window 25 to 32 s).
struct Shot {
    float t;      // seconds since the shot started, keeps running after the stop
    float tShot;  // shot time, frozen at the stop
    float tStop;  // stop time, < 0 while brewing
    float grams;  // scale reading
    float flow;   // g/s
    float pressure, temp;
    float target, windowStart, windowEnd;
    bool stopped;
    int phase; // 0 preinfusion, 1 ramp, 2 extraction, 3 last drops, 4 done
};

// Per-run knobs a variant may honour.
struct Knobs {
    uint8_t lite;  // variant-specific reduction: bloom no heart rosette, ripples 4 drops, orbit no outer ring
    bool reduced;  // reduced motion
};

struct Variant {
    const char *name;
    void (*create)(lv_obj_t *scr, const Knobs &k); // the field, as the first children of scr
    void (*update)(const Shot &s, float dt);        // on the data tick
    void (*destroy)();                              // before scr is deleted
};

// Time spent in a variant's own pixel loop during the current frame (bloom's span renderer), microseconds.
extern volatile int64_t g_spanUs;
// Pixels the delta path wrote in the current frame, and whether it repainted the whole field.
extern volatile uint32_t g_deltaPx;
extern volatile uint32_t g_fullFrames;

// Knobs of the optimised Bloom (BloomFieldAnim.cpp), set by AnimBench before each run.
struct BloomFieldConfig {
    bool rotate = true;
    float rim = 240;
};
extern BloomFieldConfig g_fieldConfig;

extern const Variant BLOOM;
extern const Variant BLOOM_FIELD;
extern const Variant BLOOM_OBJS;
extern const Variant RIPPLES;
extern const Variant ORBIT;

} // namespace anita::bench

#endif
