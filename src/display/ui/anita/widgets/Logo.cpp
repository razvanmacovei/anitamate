#include "Logo.h"

#include "../theme.h"
#include <cmath>

namespace anita {

namespace {

// The AnitaMate mark as in the mockups (docs/design/final/html/build.py LOGO, a 152 unit square): a dark ring, a
// rust disc, a cream bean tilted 25 degrees with a rust crease, and two pale highlight arcs. Everything is flat and
// opaque (the highlight is the 75% cream blended over rust once, not drawn translucent).
constexpr uint32_t LOGO_RING_HEX = 0x121010;
constexpr float UNITS = 152.0f;
constexpr float TILT = 25.0f * 3.14159265f / 180.0f;

void drawLogo(lv_event_t *e) {
    lv_obj_t *obj = lv_event_get_target(e);
    lv_draw_ctx_t *ctx = lv_event_get_draw_ctx(e);
    lv_area_t a;
    lv_obj_get_coords(obj, &a);
    const float k = lv_area_get_width(&a) / UNITS; // px per logo unit
    const float cx = (a.x1 + a.x2 + 1) / 2.0f;
    const float cy = (a.y1 + a.y2 + 1) / 2.0f;
    const float cosT = cosf(TILT);
    const float sinT = sinf(TILT);
    // Bean frame (origin at the centre, rotated by the tilt) to screen.
    auto bean = [&](float x, float y) {
        return lv_point_t{static_cast<lv_coord_t>(lroundf(cx + (x * cosT - y * sinT) * k)),
                          static_cast<lv_coord_t>(lroundf(cy + (x * sinT + y * cosT) * k))};
    };

    lv_draw_rect_dsc_t disc;
    lv_draw_rect_dsc_init(&disc);
    disc.radius = LV_RADIUS_CIRCLE;
    disc.bg_opa = LV_OPA_COVER;
    disc.bg_color = lv_color_hex(LOGO_RING_HEX);
    lv_draw_rect(ctx, &disc, &a);
    const auto inset = static_cast<lv_coord_t>(lroundf(10 * k));
    const lv_area_t inner = {static_cast<lv_coord_t>(a.x1 + inset), static_cast<lv_coord_t>(a.y1 + inset),
                             static_cast<lv_coord_t>(a.x2 - inset), static_cast<lv_coord_t>(a.y2 - inset)};
    disc.bg_color = theme::RUST;
    lv_draw_rect(ctx, &disc, &inner);

    // Bean: an ellipse rx 28, ry 42 as a 14-point polygon (LVGL adds one mask per edge and holds 16 at most).
    constexpr int BEAN_POINTS = 14;
    lv_point_t outline[BEAN_POINTS];
    for (int i = 0; i < BEAN_POINTS; i++) {
        const float t = 6.2831853f * i / BEAN_POINTS;
        outline[i] = bean(28 * cosf(t), 42 * sinf(t));
    }
    lv_draw_rect_dsc_t fill;
    lv_draw_rect_dsc_init(&fill);
    fill.bg_color = theme::CREAM;
    fill.bg_opa = LV_OPA_COVER;
    lv_draw_polygon(ctx, &fill, outline, BEAN_POINTS);

    // Crease: the quadratic curve M -6 -38 Q 15 0 -8 38 in the bean frame.
    lv_draw_line_dsc_t line;
    lv_draw_line_dsc_init(&line);
    line.color = theme::RUST;
    line.width = static_cast<lv_coord_t>(LV_MAX(1, lroundf(5 * k)));
    line.round_start = 1;
    line.round_end = 1;
    constexpr int STEPS = 8;
    lv_point_t prev = bean(-6, -38);
    for (int i = 1; i <= STEPS; i++) {
        const float t = static_cast<float>(i) / STEPS;
        const float u = 1 - t;
        const lv_point_t p = bean(u * u * -6 + 2 * u * t * 15 + t * t * -8, u * u * -38 + 2 * u * t * 0 + t * t * 38);
        lv_draw_line(ctx, &line, &prev, &p);
        prev = p;
    }

    // Highlights: two arcs of r 57 on the left and the right of the disc.
    lv_draw_arc_dsc_t arc;
    lv_draw_arc_dsc_init(&arc);
    arc.color = lv_color_mix(theme::CREAM, theme::RUST, 191); // 75 % cream
    arc.width = static_cast<lv_coord_t>(LV_MAX(1, lroundf(3.5f * k)));
    arc.rounded = 1;
    const lv_point_t c = {static_cast<lv_coord_t>(lroundf(cx)), static_cast<lv_coord_t>(lroundf(cy))};
    const auto r = static_cast<uint16_t>(lroundf(57 * k + arc.width / 2.0f));
    lv_draw_arc(ctx, &arc, &c, r, 157, 241);
    lv_draw_arc(ctx, &arc, &c, r, 337, 61);
}

} // namespace

lv_obj_t *createLogo(lv_obj_t *parent, lv_coord_t cx, lv_coord_t cy, lv_coord_t d) {
    lv_obj_t *obj = theme::box(parent);
    lv_obj_set_size(obj, d, d);
    lv_obj_set_pos(obj, cx - d / 2, cy - d / 2);
    lv_obj_add_event_cb(obj, drawLogo, LV_EVENT_DRAW_MAIN, nullptr);
    return obj;
}

} // namespace anita
