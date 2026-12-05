#include "ActionCircle.h"

#include "../theme.h"

namespace anita {

namespace {

void clickCb(lv_event_t *e) {
    auto fn = reinterpret_cast<Action>(lv_event_get_user_data(e));
    if (fn != nullptr)
        fn();
}

lv_coord_t diameterOf(ActionCircle::Kind kind) {
    switch (kind) {
    case ActionCircle::Kind::Primary:
        return theme::PRIMARY_D;
    case ActionCircle::Kind::Secondary:
        return theme::SECONDARY_D;
    default:
        return theme::SMALL_D;
    }
}

lv_coord_t extOf(lv_coord_t diameter) { return LV_MAX(0, (88 - diameter + 1) / 2); }

} // namespace

void onClick(lv_obj_t *obj, Action fn) {
    if (obj == nullptr || fn == nullptr)
        return;
    lv_obj_add_flag(obj, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(obj, clickCb, LV_EVENT_CLICKED, reinterpret_cast<void *>(fn));
}

void ActionCircle::create(lv_obj_t *parent, Kind kind, lv_coord_t cx, lv_coord_t cy, Glyph glyph, const char *caption,
                          Action action, lv_coord_t captionTop, lv_coord_t diameter) {
    kind_ = kind;
    glyph_ = glyph;
    const lv_coord_t d = diameter > 0 ? diameter : diameterOf(kind);
    obj_ = lv_obj_create(parent);
    lv_obj_remove_style_all(obj_);
    lv_obj_clear_flag(obj_, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICK_FOCUSABLE);
    lv_obj_add_flag(obj_, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_size(obj_, d, d);
    lv_obj_set_pos(obj_, cx - d / 2, cy - d / 2);
    lv_obj_set_ext_click_area(obj_, extOf(d));
    lv_obj_add_style(obj_, const_cast<lv_style_t *>(&theme::styles().pressed), LV_STATE_PRESSED);
    applyRing();
    lv_obj_add_event_cb(obj_, drawCb, LV_EVENT_DRAW_MAIN_END, this);
    if (action != nullptr)
        onClick(obj_, action);

    if (caption != nullptr) {
        caption_ = theme::label(parent, &theme::styles().label, caption);
        theme::placeCentered(caption_, captionTop >= 0 ? captionTop : cy + d / 2 + 12, cx);
    }
}

void ActionCircle::applyRing() {
    const theme::Styles &s = theme::styles();
    lv_obj_remove_style(obj_, const_cast<lv_style_t *>(&s.ringPrimary), LV_PART_MAIN);
    lv_obj_remove_style(obj_, const_cast<lv_style_t *>(&s.ringSecondary), LV_PART_MAIN);
    lv_obj_remove_style(obj_, const_cast<lv_style_t *>(&s.ringDisabled), LV_PART_MAIN);
    const lv_style_t *ring = !enabled_ ? &s.ringDisabled : kind_ == Kind::Primary ? &s.ringPrimary : &s.ringSecondary;
    lv_obj_add_style(obj_, const_cast<lv_style_t *>(ring), LV_PART_MAIN);
}

void ActionCircle::drawCb(lv_event_t *e) {
    auto *self = static_cast<ActionCircle *>(lv_event_get_user_data(e));
    lv_area_t a;
    lv_obj_get_coords(self->obj_, &a);
    const lv_point_t c = {static_cast<lv_coord_t>((a.x1 + a.x2 + 1) / 2), static_cast<lv_coord_t>((a.y1 + a.y2 + 1) / 2)};
    // The glyph keeps its size in every circle (as in the mockups); only the ring changes.
    drawGlyph(lv_event_get_draw_ctx(e), self->glyph_, c, 24, self->enabled_ ? theme::INK : theme::GRAD, 2);
}

void ActionCircle::setGlyph(Glyph glyph) {
    if (glyph == glyph_)
        return;
    glyph_ = glyph;
    lv_obj_invalidate(obj_);
}

void ActionCircle::setCaption(const char *caption) {
    if (caption_ != nullptr)
        theme::setText(caption_, caption);
}

void ActionCircle::setEnabled(bool enabled) {
    if (enabled == enabled_)
        return;
    enabled_ = enabled;
    if (enabled) {
        lv_obj_clear_state(obj_, LV_STATE_DISABLED);
        lv_obj_add_flag(obj_, LV_OBJ_FLAG_CLICKABLE);
    } else {
        lv_obj_add_state(obj_, LV_STATE_DISABLED);
        lv_obj_clear_flag(obj_, LV_OBJ_FLAG_CLICKABLE);
    }
    applyRing();
    lv_obj_invalidate(obj_);
}

void ActionCircle::setKind(Kind kind) {
    if (kind == kind_)
        return;
    kind_ = kind;
    applyRing();
}

void ActionCircle::setVisible(bool visible) {
    theme::setVisible(obj_, visible);
    theme::setVisible(caption_, visible);
}

} // namespace anita
