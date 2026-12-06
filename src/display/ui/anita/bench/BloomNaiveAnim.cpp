// Bench adapter for "Bloom" built from 21 plain lv_obj circles (the recipe's comparison variant).
// Only built by env:display-anim-bench.
#ifdef ANITA_ANIM_BENCH
#ifdef ANIM_BENCH_FAST
#pragma GCC optimize("O3", "fast-math") // bench knob: does the compiler alone close the gap?
#endif
#include "BenchTypes.h"
#include <lvgl.h>

#define BLOOM_NAIVE 1
#define bloom bloom_naive
#include "bloom_impl.h"
#undef bloom

namespace anita::bench {
namespace {
void create(lv_obj_t *scr, const Knobs &k) {
    bloom_naive::g_lite = k.lite;
    bloom_naive::create(scr);
}
void update(const Shot &s, float) {
    bloom_naive::State st;
    st.t = s.t;
    st.grams = s.grams;
    st.target = s.target;
    st.windowStart = s.windowStart;
    st.windowEnd = s.windowEnd;
    st.flow = s.flow;
    st.tStop = s.tStop;
    bloom_naive::update(st);
}
void destroy() {}
} // namespace
const Variant BLOOM_OBJS = {"bloom-naive", create, update, destroy};
} // namespace anita::bench
#endif
