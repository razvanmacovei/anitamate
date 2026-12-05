// Bench adapter for the optimised Bloom (widgets/BloomField). Only built by env:display-anim-bench.
#ifdef ANITA_ANIM_BENCH
#include "../widgets/BloomField.h"
#include "BenchTypes.h"
#include <lvgl.h>

namespace anita::bench {

BloomField g_field;
BloomFieldConfig g_fieldConfig;

namespace {
void create(lv_obj_t *scr, const Knobs &k) {
    BloomField::Options o;
    o.heart = k.lite == 0;
    o.rotate = g_fieldConfig.rotate;
    o.rim = g_fieldConfig.rim;
    g_field.create(scr, o);
    g_field.setFrameBuffer(nullptr);
    g_field.clearProtected();
}
void update(const Shot &s, float dt) {
    BloomField::State st;
    st.t = s.t;
    st.grams = s.grams;
    st.target = s.target;
    st.windowStart = s.windowStart;
    st.windowEnd = s.windowEnd;
    st.tStop = s.tStop;
    g_field.update(st, dt);
    g_spanUs += g_field.stats().us;
    g_deltaPx += g_field.stats().deltaPx;
    g_fullFrames += g_field.stats().full;
}
void destroy() {
    g_field.setFrameBuffer(nullptr);
    g_field.clearOverlays();
    g_field.clearProtected();
}
} // namespace
const Variant BLOOM_FIELD = {"bloomfield", create, update, destroy};
} // namespace anita::bench
#endif
