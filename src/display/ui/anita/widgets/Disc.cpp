#include "Disc.h"

#include "../theme.h"
#include <math.h>

namespace anita {

namespace {
constexpr lv_coord_t CY = 394, BOX = 88;
constexpr float R = 36;
float glyphSize(Icon icon) {
    switch (icon) {
    case Icon::Play:
    case Icon::Power:
        return 30;
    case Icon::Flush:
        return 32;
    default:
        return 28;
    }
}
inline float ease(float v, float target, float dt, float tau) { return v + (target - v) * (1 - expf(-dt / tau)); }
} // namespace

void Disc::create(lv_obj_t *parent) {
    obj_ = lv_obj_create(parent);
    lv_obj_remove_style_all(obj_);
    lv_obj_clear_flag(obj_, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_pos(obj_, cx_ - BOX / 2, CY - BOX / 2);
    lv_obj_set_size(obj_, BOX, BOX);
    lv_obj_add_event_cb(obj_, eventCb, LV_EVENT_ALL, this);
    lv_obj_add_flag(obj_, LV_OBJ_FLAG_HIDDEN);
}

void Disc::setCenterX(lv_coord_t cx) {
    if (cx == cx_)
        return;
    lv_obj_invalidate(obj_);
    cx_ = cx;
    lv_obj_set_x(obj_, cx_ - BOX / 2);
    changed();
}

void Disc::set(Kind kind, Icon icon, Action action, bool dimGlyph) {
    want_ = kind;
    wantIcon_ = kind == Kind::None ? Icon::None : icon;
    wantDim_ = dimGlyph;
    action_ = kind == Kind::None ? nullptr : action;
    if (kind != Kind::None && action != nullptr)
        lv_obj_add_flag(obj_, LV_OBJ_FLAG_CLICKABLE);
    else
        lv_obj_clear_flag(obj_, LV_OBJ_FLAG_CLICKABLE);
}

bool Disc::step(float dt, float swell) {
    const float k0 = k_, s0 = solid_, d0 = dim_, w0 = swell_, i0 = iconK_[0], i1 = iconK_[1];
    const bool on = want_ != Kind::None;
    if (on && k_ < 0.05f) { // appearing from nothing: take the new look at once
        icon_[0] = wantIcon_;
        iconK_[0] = 1;
        icon_[1] = Icon::None;
        iconK_[1] = 0;
        solid_ = want_ == Kind::Solid ? 1 : 0;
        dim_ = wantDim_ ? 0.55f : 1;
    }
    k_ = ease(k_, on ? 1 : 0, dt, 0.07f);
    if (on) {
        solid_ = ease(solid_, want_ == Kind::Solid ? 1 : 0, dt, 0.08f);
        dim_ = ease(dim_, wantDim_ ? 0.55f : 1, dt, 0.1f);
        if (wantIcon_ != icon_[0]) { // cross-fade: the current glyph becomes the previous one
            icon_[1] = icon_[0];
            iconK_[1] = iconK_[0];
            icon_[0] = wantIcon_;
            iconK_[0] = 0;
        }
        iconK_[0] = ease(iconK_[0], 1, dt, 0.05f);
        iconK_[1] = ease(iconK_[1], 0, dt, 0.05f);
    }
    swell_ = swell;
    if (fabsf(k_ - (on ? 1 : 0)) < 0.004f)
        k_ = on ? 1 : 0;
    const bool moved = fabsf(k_ - k0) > 0.002f || fabsf(solid_ - s0) > 0.002f || fabsf(dim_ - d0) > 0.002f ||
                       fabsf(swell_ - w0) > 0.0005f || fabsf(iconK_[0] - i0) > 0.002f || fabsf(iconK_[1] - i1) > 0.002f;
    if (moved)
        changed();
    theme::setVisible(obj_, k_ > 0.003f);
    return moved;
}

void Disc::snap() {
    k_ = want_ != Kind::None ? 1 : 0;
    solid_ = want_ == Kind::Solid ? 1 : 0;
    dim_ = wantDim_ ? 0.55f : 1;
    icon_[0] = wantIcon_;
    iconK_[0] = 1;
    icon_[1] = Icon::None;
    iconK_[1] = 0;
    swell_ = 1;
    theme::setVisible(obj_, k_ > 0.003f);
    changed();
}

void Disc::eventCb(lv_event_t *e) {
    auto *self = static_cast<Disc *>(lv_event_get_user_data(e));
    switch (lv_event_get_code(e)) {
    case LV_EVENT_DRAW_MAIN:
        self->draw(lv_event_get_draw_ctx(e));
        break;
    case LV_EVENT_PRESSED:
        self->pressed_ = true;
        self->changed();
        break;
    case LV_EVENT_RELEASED:
    case LV_EVENT_PRESS_LOST:
        self->pressed_ = false;
        self->changed();
        break;
    case LV_EVENT_CLICKED:
        if (self->action_ != nullptr && self->k_ > 0.5f)
            self->action_();
        break;
    default:
        break;
    }
}

void Disc::draw(lv_draw_ctx_t *ctx) {
    if (k_ <= 0.003f)
        return;
    const float sc = (0.92f + 0.08f * k_) * swell_, r = R * sc, k = k_ > 1 ? 1 : k_;
    paintDisc(ctx, cx_, CY, r, theme::CREAM, theme::opa((0.14f + 0.86f * solid_) * k));
    for (int i = 0; i < 2; i++) {
        if (icon_[i] == Icon::None || iconK_[i] <= 0.01f)
            continue;
        const float gs = glyphSize(icon_[i]) * sc;
        if (solid_ > 0.01f)
            paintIcon(ctx, icon_[i], cx_, CY, gs, 2.0f, theme::DEEP, theme::opa(iconK_[i] * solid_ * k));
        if (solid_ < 0.99f)
            paintIcon(ctx, icon_[i], cx_, CY, gs, 1.8f, theme::CREAM, theme::opa(iconK_[i] * (1 - solid_) * dim_ * k));
    }
    if (pressed_ && action_ != nullptr)
        paintDisc(ctx, cx_, CY, r, solid_ > 0.5f ? theme::DEEP : theme::CREAM, theme::opa(0.14f));
}

} // namespace anita
