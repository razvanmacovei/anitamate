// Bench adapter for "Bloom" (span renderer). Only built by env:display-anim-bench.
#ifdef ANITA_ANIM_BENCH
#ifdef ANIM_BENCH_FAST
#pragma GCC optimize("O3", "fast-math") // bench knob: does the compiler alone close the gap?
#endif
#include "BenchTypes.h"
#include <lvgl.h>

#include <esp_timer.h>
#define BLOOM_NAIVE 0
#define BLOOM_PROFILE_BEGIN() const int64_t bloomT0 = esp_timer_get_time()
#define BLOOM_PROFILE_END(pixels) anita::bench::g_spanUs += esp_timer_get_time() - bloomT0
#include "bloom_impl.h"

namespace anita::bench {
namespace {
void create(lv_obj_t *scr, const Knobs &k) {
    bloom::g_lite = k.lite;
    bloom::create(scr);
}
void update(const Shot &s, float) {
    bloom::State st;
    st.t = s.t;
    st.grams = s.grams;
    st.target = s.target;
    st.windowStart = s.windowStart;
    st.windowEnd = s.windowEnd;
    st.flow = s.flow;
    st.tStop = s.tStop;
    bloom::update(st);
}
void destroy() {}
} // namespace
const Variant BLOOM = {"bloom", create, update, destroy};
} // namespace anita::bench
#endif
