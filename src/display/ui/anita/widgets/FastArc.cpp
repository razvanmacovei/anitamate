// See FastArc.h.
#ifdef ANITA_FAST_ARCS
#include "FastArc.h"

#include <initializer_list>
#include <math.h>
#include <stdint.h>

namespace anita {

namespace {
inline float clamp01(float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }
inline float fsqrt(float x) { // x > 0; libm's sqrtf is a call on this target
    union {
        float f;
        uint32_t i;
    } u{x};
    u.i = 0x5f3759df - (u.i >> 1);
    float y = u.f;
    y = y * (1.5f - 0.5f * x * y * y);
    y = y * (1.5f - 0.5f * x * y * y);
    return x * y;
}
} // namespace

void fastArc(lv_draw_ctx_t *ctx, float cx, float cy, float rMid, float w, float a0, float a1, lv_color_t color,
             lv_opa_t opa, bool round) {
    if (a1 < a0) {
        const float t = a0;
        a0 = a1;
        a1 = t;
    }
    const float rIn = rMid - w / 2, rOut = rMid + w / 2, rc = w / 2;
    const float k = 3.14159265f / 180;
    const float u0x = cosf(a0 * k), u0y = sinf(a0 * k), u1x = cosf(a1 * k), u1y = sinf(a1 * k);
    const float c0x = cx + rMid * u0x, c0y = cy + rMid * u0y, c1x = cx + rMid * u1x, c1y = cy + rMid * u1y;
    // bounding box of the segment and its caps
    float bx1 = 1e9f, by1 = 1e9f, bx2 = -1e9f, by2 = -1e9f;
    for (float a = a0;; a += 4) {
        const float aa = a < a1 ? a : a1;
        for (const float r : {rIn - 1, rOut + 1}) {
            const float x = cx + r * cosf(aa * k), y = cy + r * sinf(aa * k);
            bx1 = fminf(bx1, x);
            bx2 = fmaxf(bx2, x);
            by1 = fminf(by1, y);
            by2 = fmaxf(by2, y);
        }
        if (aa >= a1)
            break;
    }
    lv_area_t box = {static_cast<lv_coord_t>(floorf(bx1 - rc - 1)), static_cast<lv_coord_t>(floorf(by1 - rc - 1)),
                     static_cast<lv_coord_t>(ceilf(bx2 + rc + 1)), static_cast<lv_coord_t>(ceilf(by2 + rc + 1))};
    lv_area_t clip;
    if (!_lv_area_intersect(&clip, &box, ctx->clip_area))
        return;
    const lv_coord_t stride = lv_area_get_width(ctx->buf_area);
    auto *buf = static_cast<lv_color_t *>(ctx->buf);
    const float ro2 = (rOut + 1) * (rOut + 1), ri2 = rIn > 1 ? (rIn - 1) * (rIn - 1) : 0;
    for (lv_coord_t y = clip.y1; y <= clip.y2; y++) {
        const float py = y + 0.5f - cy, py2 = py * py;
        if (py2 >= ro2)
            continue;
        const float xo = fsqrt(ro2 - py2), xi = py2 < ri2 ? fsqrt(ri2 - py2) : 0;
        lv_color_t *row = buf + (y - ctx->buf_area->y1) * stride - ctx->buf_area->x1;
        // the candidate spans of this row: left and right of the centre, or one chord where the hole is not crossed
        const float spans[2][2] = {{cx - xo, xi > 0 ? cx - xi : cx + xo}, {cx + xi, cx + xo}};
        for (int s = 0; s < (xi > 0 ? 2 : 1); s++) {
            const lv_coord_t xa = LV_MAX(clip.x1, static_cast<lv_coord_t>(floorf(spans[s][0])));
            const lv_coord_t xb = LV_MIN(clip.x2, static_cast<lv_coord_t>(ceilf(spans[s][1])));
            for (lv_coord_t x = xa; x <= xb; x++) {
                const float px = x + 0.5f - cx;
                const float d2 = px * px + py2;
                const float d = d2 > 0 ? fsqrt(d2) : 0;
                const float rad = clamp01(fminf(d - rIn, rOut - d) + 0.5f);
                const float s0 = u0x * py - u0y * px, s1 = px * u1y - py * u1x; // distances to the end rays
                float cov = rad * clamp01(fminf(s0, s1) + 0.5f);
                if (round && cov < 1) {
                    const float lim = (rc + 0.5f) * (rc + 0.5f);
                    const float e0x = x + 0.5f - c0x, e0y = y + 0.5f - c0y, e1x = x + 0.5f - c1x, e1y = y + 0.5f - c1y;
                    const float q0 = e0x * e0x + e0y * e0y, q1 = e1x * e1x + e1y * e1y;
                    if (q0 < lim)
                        cov = fmaxf(cov, clamp01(rc + 0.5f - fsqrt(q0 + 1e-6f)));
                    if (q1 < lim)
                        cov = fmaxf(cov, clamp01(rc + 0.5f - fsqrt(q1 + 1e-6f)));
                }
                if (cov <= 0.002f)
                    continue;
                const lv_opa_t a = static_cast<lv_opa_t>(cov * opa + 0.5f);
                row[x] = a >= LV_OPA_MAX ? color : lv_color_mix(color, row[x], a);
            }
        }
    }
}

} // namespace anita

#endif
