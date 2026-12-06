#include "SideArcs.h"

#include "../theme.h"

namespace {
// The v1 "Manometer" colours this bench overlay was measured with.
const lv_color_t SCALE = lv_color_hex(0xAD9A84), RUST = lv_color_hex(0x8C3D21), GRAD = lv_color_hex(0xCEBEAD);
const lv_color_t CARAMEL = lv_color_hex(0xAD7942), ROAST = lv_color_hex(0x5A493A);
} // namespace
#include <algorithm>
#ifdef ANITA_FAST_ARCS
#include "../widgets/FastArc.h"
#endif

namespace anita {

namespace {

constexpr float CX = 240.0f;
constexpr float CY = 240.0f;
constexpr float R_ARC = 226.0f;     // centreline of track and value
constexpr float R_GRAD_IN = 209.0f; // printed graduations r 209..217
constexpr float R_GRAD_OUT = 217.0f;
constexpr float R_INDEX_IN = 214.0f; // setpoint index r 214..236
constexpr float R_INDEX_OUT = 236.0f;
constexpr float SWEEP = 100.0f;
constexpr float LEFT_BOTTOM = 130.0f;  // value = min
constexpr float RIGHT_BOTTOM = 50.0f;
constexpr int GRADUATIONS = 5;
constexpr int FAULT_DASHES = 7; // 13 equal parts, dashes on the even ones
constexpr float TAU_MS = 80.0f;
constexpr float REDRAW_DEG = 0.25f; // about 1 px at r 226
constexpr uint32_t SETPOINT_ANIM_MS = 200;
constexpr float DEG = 3.14159265358979f / 180.0f;
constexpr lv_coord_t PAD = 6;

lv_point_t polar(float angleDeg, float r) {
    return {static_cast<lv_coord_t>(lroundf(CX + r * cosf(angleDeg * DEG))),
            static_cast<lv_coord_t>(lroundf(CY + r * sinf(angleDeg * DEG)))};
}

uint16_t norm(float angle) {
    int a = static_cast<int>(lroundf(angle)) % 360;
    if (a < 0)
        a += 360;
    return static_cast<uint16_t>(a);
}

// LVGL draws an arc between radius - width and radius; convert from a centreline radius.
uint16_t outerRadius(float centre, lv_coord_t width) { return static_cast<uint16_t>(lroundf(centre + width / 2.0f)); }

} // namespace

void SideScale::create(lv_obj_t *parent, Side side, float maxValue) {
    side_ = side;
    max_ = maxValue;
    obj_ = theme::box(parent);
    // Bounding box of the arc band (spec 3: left x 2..110, y 56..424), padded for caps.
    const lv_coord_t x = side == Side::Left ? 0 : 368;
    lv_obj_set_pos(obj_, x, 50);
    lv_obj_set_size(obj_, 112, 380);
    lv_obj_clear_flag(obj_, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(obj_, drawCb, LV_EVENT_DRAW_MAIN, this);
}

float SideScale::angleFor(float value) const {
    const float f = std::max(0.0f, std::min(1.0f, value / max_));
    return side_ == Side::Left ? LEFT_BOTTOM + SWEEP * f : RIGHT_BOTTOM - SWEEP * f;
}

void SideScale::setMode(Mode mode) {
    requested_ = mode;
    applyMode();
}

void SideScale::setForcedMode(Mode mode) {
    forced_ = true;
    forcedMode_ = mode;
    applyMode();
}

void SideScale::clearForcedMode() {
    forced_ = false;
    applyMode();
}

void SideScale::applyMode() {
    const Mode effective = forced_ ? forcedMode_ : requested_;
    if (effective == mode_)
        return;
    mode_ = effective;
    invalidateAll();
}

void SideScale::setValue(float value) { target_ = std::isnan(value) ? 0.0f : value; }

void SideScale::setSetpoint(float value, bool animate) {
    const bool none = std::isnan(value) || value < 0.0f;
    if (none) {
        if (!std::isnan(setpoint_)) {
            lv_anim_del(this, setpointAnimCb);
            invalidateSector(setpointAngle_, setpointAngle_, R_INDEX_IN, R_INDEX_OUT);
            setpoint_ = NAN;
            setpointAngle_ = NAN;
        }
        return;
    }
    if (!std::isnan(setpoint_) && fabsf(value - setpoint_) < 0.01f)
        return;
    const float to = angleFor(value);
    const bool hadIndex = !std::isnan(setpointAngle_);
    setpoint_ = value;
    lv_anim_del(this, setpointAnimCb);
    if (animate && hadIndex && obj_ != nullptr) {
        lv_anim_t a;
        lv_anim_init(&a);
        lv_anim_set_var(&a, this);
        lv_anim_set_exec_cb(&a, setpointAnimCb);
        lv_anim_set_values(&a, static_cast<int32_t>(setpointAngle_ * 100.0f), static_cast<int32_t>(to * 100.0f));
        lv_anim_set_time(&a, SETPOINT_ANIM_MS);
        lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
        lv_anim_start(&a);
        return;
    }
    if (hadIndex)
        invalidateSector(setpointAngle_, setpointAngle_, R_INDEX_IN, R_INDEX_OUT);
    setpointAngle_ = to;
    invalidateSector(to, to, R_INDEX_IN, R_INDEX_OUT);
}

void SideScale::setpointAnimCb(void *var, int32_t value) {
    auto *self = static_cast<SideScale *>(var);
    const float angle = value / 100.0f;
    self->invalidateSector(self->setpointAngle_, angle, R_INDEX_IN, R_INDEX_OUT);
    self->setpointAngle_ = angle;
}

void SideScale::setVisible(bool visible) { theme::setVisible(obj_, visible); }

void SideScale::tick(uint32_t dtMs) {
    const float alpha = 1.0f - expf(-static_cast<float>(dtMs) / TAU_MS);
    smoothed_ += (target_ - smoothed_) * alpha;
    if (fabsf(target_ - smoothed_) < max_ * 0.0005f)
        smoothed_ = target_;
    const float from = angleFor(drawnValue_);
    const float to = angleFor(smoothed_);
    if (fabsf(to - from) < REDRAW_DEG && !(smoothed_ <= 0.0f && drawnValue_ > 0.0f))
        return;
    drawnValue_ = smoothed_;
    if (mode_ == Mode::Ok)
        invalidateSector(from, to, R_ARC - 4, R_ARC + 4);
}

void SideScale::snap() {
    smoothed_ = target_;
    if (drawnValue_ != target_) {
        drawnValue_ = target_;
        invalidateAll();
    }
}

void SideScale::invalidateAll() {
    if (obj_ != nullptr)
        lv_obj_invalidate(obj_);
}

// Bounding box of the ring sector a1..a2 between rIn and rOut, padded; sampled every 5 deg so the extremes
// in between are covered.
void SideScale::invalidateSector(float a1, float a2, float rIn, float rOut) {
    if (obj_ == nullptr || std::isnan(a1) || std::isnan(a2))
        return;
    const float lo = std::min(a1, a2);
    const float hi = std::max(a1, a2);
    lv_area_t area = {LV_COORD_MAX, LV_COORD_MAX, LV_COORD_MIN, LV_COORD_MIN};
    auto grow = [&area](lv_point_t p) {
        area.x1 = LV_MIN(area.x1, p.x);
        area.y1 = LV_MIN(area.y1, p.y);
        area.x2 = LV_MAX(area.x2, p.x);
        area.y2 = LV_MAX(area.y2, p.y);
    };
    for (float a = lo;; a += 5.0f) {
        const float angle = std::min(a, hi);
        grow(polar(angle, rIn));
        grow(polar(angle, rOut));
        if (angle >= hi)
            break;
    }
    area.x1 -= PAD;
    area.y1 -= PAD;
    area.x2 += PAD;
    area.y2 += PAD;
    lv_obj_invalidate_area(obj_, &area);
}

void SideScale::drawCb(lv_event_t *e) {
    static_cast<SideScale *>(lv_event_get_user_data(e))->draw(lv_event_get_draw_ctx(e));
}

void SideScale::draw(lv_draw_ctx_t *ctx) {
    const lv_point_t center = {static_cast<lv_coord_t>(CX), static_cast<lv_coord_t>(CY)};
    const float bottom = side_ == Side::Left ? LEFT_BOTTOM : RIGHT_BOTTOM;
    const float dir = side_ == Side::Left ? 1.0f : -1.0f; // angle direction from bottom to top

    // 1. Printed graduations (v3 turns them off: -DANITA_NO_GRADUATIONS, bench only for now).
#ifndef ANITA_NO_GRADUATIONS
    lv_draw_line_dsc_t line;
    lv_draw_line_dsc_init(&line);
    line.color = SCALE;
    line.width = 2;
    for (int i = 0; i < GRADUATIONS; i++) {
        const float a = bottom + dir * SWEEP * i / (GRADUATIONS - 1);
        const lv_point_t p1 = polar(a, R_GRAD_IN);
        const lv_point_t p2 = polar(a, R_GRAD_OUT);
        lv_draw_line(ctx, &line, &p1, &p2);
    }
#endif

    lv_draw_arc_dsc_t arc;
    lv_draw_arc_dsc_init(&arc);

    // Error: 7 rust dashes, nothing else.
    if (mode_ == Mode::Error) {
        arc.color = RUST;
        arc.width = 3;
        arc.rounded = 0;
        const float part = SWEEP / (2 * FAULT_DASHES - 1);
        for (int i = 0; i < FAULT_DASHES; i++) {
            const float a1 = bottom + dir * part * (2 * i);
            const float a2 = bottom + dir * part * (2 * i + 1);
#ifdef ANITA_FAST_ARCS
            fastArc(ctx, CX, CY, R_ARC, arc.width, std::min(a1, a2), std::max(a1, a2), arc.color, LV_OPA_COVER, false);
#else
            lv_draw_arc(ctx, &arc, &center, outerRadius(R_ARC, arc.width), norm(std::min(a1, a2)), norm(std::max(a1, a2)));
#endif
        }
        return;
    }

    // 2. Track.
    arc.color = GRAD;
    arc.width = 2;
    arc.rounded = 1;
    const float top = bottom + dir * SWEEP;
#ifdef ANITA_FAST_ARCS
    fastArc(ctx, CX, CY, R_ARC, arc.width, std::min(bottom, top), std::max(bottom, top), arc.color, LV_OPA_COVER, true);
#else
    lv_draw_arc(ctx, &arc, &center, outerRadius(R_ARC, arc.width), norm(std::min(bottom, top)), norm(std::max(bottom, top)));
#endif

    if (mode_ != Mode::Ok)
        return;

    // 3. Value: whole degrees with lv_draw_arc, the last fraction of a degree as a chord, so the end moves
    // in 1 px steps although LVGL arc angles are integers.
    if (drawnValue_ > 0.0f) {
        const lv_color_t color = side_ == Side::Left ? CARAMEL : ROAST;
        const float end = angleFor(drawnValue_);
#ifdef ANITA_FAST_ARCS // fractional angles directly: the end moves smoothly without the arc + chord trick
        fastArc(ctx, CX, CY, R_ARC, 4, std::min(bottom, end), std::max(bottom, end), color, LV_OPA_COVER, true);
#else
        const float whole = side_ == Side::Left ? floorf(end) : ceilf(end);
        arc.color = color;
        arc.width = 4;
        if ((whole - bottom) * dir >= 1.0f) {
            const float a1 = std::min(bottom, whole);
            const float a2 = std::max(bottom, whole);
            lv_draw_arc(ctx, &arc, &center, outerRadius(R_ARC, arc.width), norm(a1), norm(a2));
        }
        lv_draw_line_dsc_t chord;
        lv_draw_line_dsc_init(&chord);
        chord.color = color;
        chord.width = 4;
        chord.round_start = 1;
        chord.round_end = 1;
        const float from = (whole - bottom) * dir >= 0.0f ? whole : bottom;
        const lv_point_t p1 = polar(from, R_ARC);
        const lv_point_t p2 = polar(end, R_ARC);
        lv_draw_line(ctx, &chord, &p1, &p2);
#endif
    }

    // 4. Setpoint index.
    if (!std::isnan(setpointAngle_)) {
        lv_draw_line_dsc_t index;
        lv_draw_line_dsc_init(&index);
        index.color = RUST;
        index.width = 4;
        index.round_start = 1;
        index.round_end = 1;
        const lv_point_t p1 = polar(setpointAngle_, R_INDEX_IN);
        const lv_point_t p2 = polar(setpointAngle_, R_INDEX_OUT);
        lv_draw_line(ctx, &index, &p1, &p2);
    }
}

void SideArcs::create(lv_obj_t *parent) {
    temperature.create(parent, SideScale::Side::Left, TEMP_MAX);
    pressure.create(parent, SideScale::Side::Right, PRESSURE_MAX);
}

void SideArcs::tick(uint32_t dtMs) {
    temperature.tick(dtMs);
    pressure.tick(dtMs);
}

void SideArcs::snap() {
    temperature.snap();
    pressure.snap();
}

void SideArcs::setVisible(bool visible) {
    temperature.setVisible(visible);
    pressure.setVisible(visible);
}

} // namespace anita
