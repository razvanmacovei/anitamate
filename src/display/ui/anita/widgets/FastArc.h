// Thin anti-aliased ring segment, drawn straight into the draw context (no LVGL masks). LVGL 8's lv_draw_arc
// builds radius and angle masks over the arc's whole bounding box, which on this board (draw buffer and mask cache
// in PSRAM) costs milliseconds per call; this visits only the few pixels per row the ring crosses.
// Bench only for now (-DANITA_FAST_ARCS in env:display-anim-bench).
#pragma once
#ifdef ANITA_FAST_ARCS

#include <lvgl.h>

namespace anita {

// Ring of width w centred on radius rMid around (cx, cy), from angle a0 to a1 in degrees (LVGL convention: 0 at
// 3 o'clock, clockwise; a1 - a0 at most 180), round caps optional. Clipped to ctx->clip_area.
void fastArc(lv_draw_ctx_t *ctx, float cx, float cy, float rMid, float w, float a0, float a1, lv_color_t color,
             lv_opa_t opa, bool round);

} // namespace anita

#endif
