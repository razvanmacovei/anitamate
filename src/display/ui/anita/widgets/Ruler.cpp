#include "Ruler.h"

#include "../theme.h"

namespace anita {

namespace {
constexpr lv_coord_t HALF_H = 12; // object reaches 12 px above and below the line (target end is 20 px tall)
// Side padding: the lit end's radius and the target end both reach 1 px past their x. Kept at 2 so LVGL's 5 px
// growth of every invalidated area stays clear of the side arc boxes (x 0..111 and 368..479).
constexpr lv_coord_t PAD = 2;
constexpr lv_coord_t LIT_MARGIN = 3; // lit bar end radius 2 plus anti-aliasing
} // namespace

void Ruler::create(lv_obj_t *parent, lv_coord_t x1, lv_coord_t x2, lv_coord_t y) {
    x1_ = x1;
    x2_ = x2;
    obj_ = theme::box(parent);
    lv_obj_set_pos(obj_, x1 - PAD, y - HALF_H);
    lv_obj_set_size(obj_, x2 - x1 + 2 * PAD, 2 * HALF_H + 1);
    lv_obj_add_event_cb(obj_, drawCb, LV_EVENT_DRAW_MAIN, this);
}

lv_coord_t Ruler::litX(float fraction) const {
    if (fraction < 0.0f)
        fraction = 0.0f;
    if (fraction > 1.0f)
        fraction = 1.0f;
    return static_cast<lv_coord_t>(x1_ + (x2_ - x1_) * fraction + 0.5f);
}

// Redraws only the strip between the old and the new end of the lit bar (a few pixels per step while brewing).
void Ruler::setProgress(float fraction) {
    const lv_coord_t px = litX(fraction);
    if (px == litPx_)
        return;
    const lv_coord_t from = litPx_ < x1_ ? x1_ : litPx_;
    litPx_ = px;
    lv_area_t a;
    lv_obj_get_coords(obj_, &a);
    const lv_coord_t dx = a.x1 - (x1_ - PAD);
    const lv_coord_t y = a.y1 + HALF_H;
    const lv_area_t strip = {static_cast<lv_coord_t>(LV_MIN(from, px) + dx - LIT_MARGIN), static_cast<lv_coord_t>(y - 3),
                             static_cast<lv_coord_t>(LV_MAX(from, px) + dx + LIT_MARGIN), static_cast<lv_coord_t>(y + 2)};
    lv_obj_invalidate_area(obj_, &strip);
}

void Ruler::setPhaseMark(float fraction) {
    const lv_coord_t px = fraction < 0.0f ? -1 : litX(fraction);
    if (px == markPx_)
        return;
    markPx_ = px;
    lv_obj_invalidate(obj_);
}

void Ruler::setTicks(bool visible) {
    if (visible == ticks_)
        return;
    ticks_ = visible;
    lv_obj_invalidate(obj_);
}

void Ruler::setTargetEnd(bool visible) {
    if (visible == targetEnd_)
        return;
    targetEnd_ = visible;
    lv_obj_invalidate(obj_);
}

void Ruler::setVisible(bool visible) { theme::setVisible(obj_, visible); }

void Ruler::drawCb(lv_event_t *e) {
    auto *self = static_cast<Ruler *>(lv_event_get_user_data(e));
    lv_draw_ctx_t *ctx = lv_event_get_draw_ctx(e);
    lv_area_t a;
    lv_obj_get_coords(self->obj_, &a);
    const lv_coord_t dx = a.x1 - (self->x1_ - PAD); // parent offset (absolute = parent-relative + dx)
    const lv_coord_t y = a.y1 + HALF_H;
    const lv_coord_t x1 = self->x1_ + dx;
    const lv_coord_t x2 = self->x2_ + dx;

    lv_draw_rect_dsc_t rect;
    lv_draw_rect_dsc_init(&rect);
    rect.bg_opa = LV_OPA_COVER;

    // Track.
    rect.bg_color = theme::GRAD;
    lv_area_t r = {x1, static_cast<lv_coord_t>(y - 1), x2, y};
    lv_draw_rect(ctx, &rect, &r);

    // Ticks at 25/50/75 %, 6 px below.
    if (self->ticks_) {
        rect.bg_color = theme::SCALE;
        for (int i = 1; i <= 3; i++) {
            const lv_coord_t x = x1 + (x2 - x1) * i / 4;
            r = {static_cast<lv_coord_t>(x - 1), static_cast<lv_coord_t>(y + 2), x, static_cast<lv_coord_t>(y + 7)};
            lv_draw_rect(ctx, &rect, &r);
        }
    }

    // Lit part, 4 px ink.
    if (self->litPx_ > self->x1_) {
        rect.bg_color = theme::INK;
        rect.radius = 2;
        r = {x1, static_cast<lv_coord_t>(y - 2), static_cast<lv_coord_t>(self->litPx_ + dx), static_cast<lv_coord_t>(y + 1)};
        lv_draw_rect(ctx, &rect, &r);
        rect.radius = 0;
    }

    // Phase mark, 2 px ink, 6 px above the line.
    if (self->markPx_ >= 0) {
        rect.bg_color = theme::INK;
        const lv_coord_t x = self->markPx_ + dx;
        r = {static_cast<lv_coord_t>(x - 1), static_cast<lv_coord_t>(y - 9), x, static_cast<lv_coord_t>(y - 3)};
        lv_draw_rect(ctx, &rect, &r);
    }

    // Target end, 3 px rust, 20 px tall.
    if (self->targetEnd_) {
        rect.bg_color = theme::RUST;
        rect.radius = 1;
        r = {static_cast<lv_coord_t>(x2 - 1), static_cast<lv_coord_t>(y - 10), static_cast<lv_coord_t>(x2 + 1),
             static_cast<lv_coord_t>(y + 9)};
        lv_draw_rect(ctx, &rect, &r);
    }
}

} // namespace anita
