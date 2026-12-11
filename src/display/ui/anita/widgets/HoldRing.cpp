#include "HoldRing.h"

#include "../theme.h"
#include "Paint.h"

#include <cmath>
#include <initializer_list>

namespace anita {

namespace {
constexpr float PI_F = 3.14159265358979f;
}

void HoldRing::create(lv_obj_t *layer) {
    obj_ = theme::box(layer);
    lv_obj_set_size(obj_, 480, 480);
    lv_obj_add_event_cb(obj_, drawCb, LV_EVENT_DRAW_MAIN, this);
    lv_obj_add_flag(obj_, LV_OBJ_FLAG_HIDDEN);
}

// The band r 229..239 between two fractions of the circle (plus the round caps).
void HoldRing::invalidate(float k0, float k1) {
    if (k1 < k0) {
        const float t = k0;
        k0 = k1;
        k1 = t;
    }
    const float a0 = -90 + 360 * k0 - 2, a1 = -90 + 360 * k1 + 2;
    float x1 = 1e9f, y1 = 1e9f, x2 = -1e9f, y2 = -1e9f;
    for (float a = a0;; a += 4) {
        const float aa = a < a1 ? a : a1;
        for (const float r : {R - 5, R + 5}) {
            const float x = 240 + r * cosf(aa * PI_F / 180), y = 240 + r * sinf(aa * PI_F / 180);
            x1 = fminf(x1, x);
            x2 = fmaxf(x2, x);
            y1 = fminf(y1, y);
            y2 = fmaxf(y2, y);
        }
        if (aa >= a1)
            break;
    }
    const lv_area_t a = {static_cast<lv_coord_t>(floorf(x1) - 1), static_cast<lv_coord_t>(floorf(y1) - 1),
                         static_cast<lv_coord_t>(ceilf(x2) + 1), static_cast<lv_coord_t>(ceilf(y2) + 1)};
    lv_obj_invalidate_area(obj_, &a);
}

void HoldRing::set(float k) {
    k = k < 0 ? 0 : (k > 1 ? 1 : k);
    if (fabsf(k - k_) < 0.002f && (k > 0) == (k_ > 0))
        return;
    const bool was = k_ > 0, now = k > 0;
    if (now && !was)
        lv_obj_clear_flag(obj_, LV_OBJ_FLAG_HIDDEN);
    if (!now && was) {
        invalidate(0, k_); // what was drawn goes
        lv_obj_add_flag(obj_, LV_OBJ_FLAG_HIDDEN);
    } else {
        invalidate(was ? k_ : 0, k);
    }
    k_ = k;
}

void HoldRing::drawCb(lv_event_t *e) {
    auto *self = static_cast<HoldRing *>(lv_event_get_user_data(e));
    if (self->k_ <= 0)
        return;
    paintArc(lv_event_get_draw_ctx(e), 240, 240, R, WIDTH, -90, -90 + 360 * self->k_, theme::CREAM, LV_OPA_COVER, true);
}

} // namespace anita
