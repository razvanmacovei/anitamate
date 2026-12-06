#include "EdgeArcs.h"

#include "../theme.h"
#include "Paint.h"

#include <initializer_list>

namespace anita {

namespace {
constexpr float PI_F = 3.14159265358979f;
inline float clamp01(float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }
lv_color_t mixColor(lv_color_t a, lv_color_t b, float k) { // k = 1: a
    return lv_color_mix(a, b, static_cast<lv_opa_t>(clamp01(k) * 255 + 0.5f));
}
} // namespace

// Invalidates the ring band r 216..240 between two angles (plus round caps), clipped to obj.
static void invalidateSector(lv_obj_t *obj, float a0, float a1) {
    if (a1 < a0) {
        const float t = a0;
        a0 = a1;
        a1 = t;
    }
    float x1 = 1e9f, y1 = 1e9f, x2 = -1e9f, y2 = -1e9f;
    for (float a = a0 - 1.5f;; a += 3) {
        const float aa = a < a1 + 1.5f ? a : a1 + 1.5f;
        for (const float r : {215.0f, 241.0f}) {
            const float x = 240 + r * cosf(aa * PI_F / 180), y = 240 + r * sinf(aa * PI_F / 180);
            x1 = fminf(x1, x);
            x2 = fmaxf(x2, x);
            y1 = fminf(y1, y);
            y2 = fmaxf(y2, y);
        }
        if (aa >= a1 + 1.5f)
            break;
    }
    lv_area_t a = {static_cast<lv_coord_t>(floorf(x1) - 2), static_cast<lv_coord_t>(floorf(y1) - 2),
                   static_cast<lv_coord_t>(ceilf(x2) + 2), static_cast<lv_coord_t>(ceilf(y2) + 2)};
    lv_obj_invalidate_area(obj, &a);
}

float EdgeArcs::angleFor(float temp, float hi) { return A0 + SPAN * clamp01((temp - TMIN) / (hi - TMIN)); }

void EdgeArcs::create(lv_obj_t *parent) {
    for (int i = 0; i < 2; i++) {
        lv_obj_t *o = theme::box(parent);
        lv_obj_set_pos(o, i == 0 ? 0 : 370, 50);
        lv_obj_set_size(o, 110, 380);
        lv_obj_add_event_cb(o, drawCb, LV_EVENT_DRAW_MAIN, this);
        (i == 0 ? left_ : right_) = o;
    }
}

void EdgeArcs::update(const State &s) {
    s_ = s;
    const int lk[6] = {s.left ? 1 : 0,
                       s.left ? static_cast<int>(lroundf(angleFor(s.temp, s.hi) * 8)) : 0,
                       s.left && !std::isnan(s.setpoint) ? static_cast<int>(lroundf(angleFor(s.setpoint, s.hi) * 8)) : -1,
                       static_cast<int>(lroundf(clamp01(s.melt) * 32)), s.fault ? 1 : 0, static_cast<int>(lroundf(s.opa * 32))};
    // only the value moved: invalidate the sector between the old and the new end
    if (lk[1] != leftKey_[1] && lk[0] == leftKey_[0] && lk[2] == leftKey_[2] && lk[3] == leftKey_[3] && lk[4] == leftKey_[4] &&
        lk[5] == leftKey_[5] && lk[0]) {
        invalidateSector(left_, leftKey_[1] / 8.0f, lk[1] / 8.0f);
        leftKey_[1] = lk[1];
    }
    bool changed = false;
    for (int i = 0; i < 6; i++)
        if (lk[i] != leftKey_[i]) {
            leftKey_[i] = lk[i];
            changed = true;
        }
    if (changed)
        lv_obj_invalidate(left_);
    const float wmax = s.yield * WMAX;
    const int rk[4] = {s.right ? 1 : 0, s.right ? static_cast<int>(lroundf(clamp01(s.grams / wmax) * 800)) : 0,
                       s.right ? (s.grams >= s.yield - 0.05f ? 1 : 0) | (s.estimated ? 2 : 0) : 0,
                       static_cast<int>(lroundf(s.opa * 32))};
    if (rk[1] != rightKey_[1] && rk[0] == rightKey_[0] && rk[2] == rightKey_[2] && rk[3] == rightKey_[3] && rk[0]) {
        invalidateSector(right_, 50 - rightKey_[1] / 8.0f, 50 - rk[1] / 8.0f);
        rightKey_[1] = rk[1];
    }
    bool rc = false;
    for (int i = 0; i < 4; i++)
        if (rk[i] != rightKey_[i]) {
            rightKey_[i] = rk[i];
            rc = true;
        }
    if (rc)
        lv_obj_invalidate(right_);
}

void EdgeArcs::drawCb(lv_event_t *e) {
    auto *self = static_cast<EdgeArcs *>(lv_event_get_user_data(e));
    lv_draw_ctx_t *ctx = lv_event_get_draw_ctx(e);
    const State &s = self->s_;
    const float op = s.opa * lv_obj_get_style_opa_recursive(lv_event_get_target(e), LV_PART_MAIN) / 255.0f;
    if (lv_event_get_target(e) == self->left_) {
        if (!s.left)
            return;
        if (s.fault) { // dashes 3 px on, 9 px off
            const float step = 12.0f / R * 180 / PI_F, dash = 3.0f / R * 180 / PI_F;
            for (float a = A0; a < A0 + SPAN; a += step)
                paintArc(ctx, 240, 240, R, 2, a, a + dash, theme::HONEY, theme::opa(op), true);
            return;
        }
        const float a = angleFor(s.temp, s.hi);
        if (a > A0 + 0.2f)
            paintArc(ctx, 240, 240, R, 2, A0, a, mixColor(theme::CREAM, theme::HONEY, s.melt), theme::opa(op), true);
        if (!std::isnan(s.setpoint)) {
            const float t = angleFor(s.setpoint, s.hi) * PI_F / 180, c = cosf(t), sn = sinf(t);
            paintLine(ctx, 240 + (R - 9) * c, 240 + (R - 9) * sn, 240 + (R + 9) * c, 240 + (R + 9) * sn, 1.5f, theme::CREAM,
                      theme::opa(0.85f * op));
        }
        return;
    }
    if (!s.right || s.yield <= 0)
        return;
    const float wmax = s.yield * WMAX, wa = 50 - 100 * clamp01(s.grams / wmax);
    const lv_color_t col = s.grams >= s.yield - 0.05f ? theme::CREAM : theme::HONEY;
    if (wa < 49.8f) {
        if (s.estimated) { // dashes 5 px on, 5 px off, from the bottom
            const float step = 10.0f / R * 180 / PI_F, dash = 5.0f / R * 180 / PI_F;
            for (float a = 50; a > wa; a -= step)
                paintArc(ctx, 240, 240, R, 2, fmaxf(wa, a - dash), a, col, theme::opa(op), false);
        } else {
            paintArc(ctx, 240, 240, R, 2, wa, 50, col, theme::opa(op), true);
        }
    }
    const float t = (50 - 100 / WMAX) * PI_F / 180, c = cosf(t), sn = sinf(t);
    paintLine(ctx, 240 + (R - 9) * c, 240 + (R - 9) * sn, 240 + (R + 9) * c, 240 + (R + 9) * sn, 1.5f, theme::CREAM,
              theme::opa(0.85f * op));
}

} // namespace anita
