#include "Glyphs.h"

#include "../theme.h"
#include <cmath>
#include <initializer_list>

namespace anita {

namespace {

struct Pen {
    lv_draw_ctx_t *ctx;
    lv_point_t c;
    float s; // px per design unit
    lv_coord_t width;
    lv_draw_line_dsc_t line;
    lv_draw_arc_dsc_t arc;
    lv_draw_rect_dsc_t dot;

    lv_point_t pt(float x, float y) const {
        return {static_cast<lv_coord_t>(lroundf(c.x + x * s)), static_cast<lv_coord_t>(lroundf(c.y + y * s))};
    }

    void seg(float x1, float y1, float x2, float y2) {
        const lv_point_t a = pt(x1, y1);
        const lv_point_t b = pt(x2, y2);
        lv_draw_line(ctx, &line, &a, &b);
    }

    void poly(std::initializer_list<lv_point_t> raw, bool close = false) {
        // raw points are design units * 10 (so tables stay integer)
        const lv_point_t *prev = nullptr;
        for (const lv_point_t &p : raw) {
            if (prev != nullptr)
                seg(prev->x / 10.0f, prev->y / 10.0f, p.x / 10.0f, p.y / 10.0f);
            prev = &p;
        }
        if (close && raw.size() > 2)
            seg(prev->x / 10.0f, prev->y / 10.0f, raw.begin()->x / 10.0f, raw.begin()->y / 10.0f);
    }

    // Arc on the stroke centreline radius r (design units), LVGL angles (0 = 3 o'clock, clockwise).
    void arcAt(float x, float y, float r, uint16_t start, uint16_t end) {
        const lv_point_t center = pt(x, y);
        const auto radius = static_cast<uint16_t>(lroundf(r * s + width / 2.0f));
        lv_draw_arc(ctx, &arc, &center, radius, start, end);
    }

    // Filled dot of radius r (design units); the diameter is rounded to whole pixels.
    void dotAt(float x, float y, float r) {
        const lv_point_t p = pt(x, y);
        const auto d = static_cast<lv_coord_t>(LV_MAX(2, lroundf(2 * r * s)));
        const lv_area_t area = {static_cast<lv_coord_t>(p.x - d / 2), static_cast<lv_coord_t>(p.y - d / 2),
                                static_cast<lv_coord_t>(p.x - d / 2 + d - 1), static_cast<lv_coord_t>(p.y - d / 2 + d - 1)};
        lv_draw_rect(ctx, &dot, &area);
    }

    // Cubic Bezier from (x0, y0) to (x3, y3) as a few straight segments (the curves are tiny).
    void bezier(float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3) {
        constexpr int STEPS = 6;
        float px = x0;
        float py = y0;
        for (int i = 1; i <= STEPS; i++) {
            const float t = static_cast<float>(i) / STEPS;
            const float u = 1 - t;
            const float x = u * u * u * x0 + 3 * u * u * t * x1 + 3 * u * t * t * x2 + t * t * t * x3;
            const float y = u * u * u * y0 + 3 * u * u * t * y1 + 3 * u * t * t * y2 + t * t * t * y3;
            seg(px, py, x, y);
            px = x;
            py = y;
        }
    }
};

// Scale: a platform on a trapezoid foot over a base line (mockup g_scale).
void drawScaleBase(Pen &p) {
    p.seg(-10, 6, 10, 6);
    p.poly({{-70, 60}, {-50, -30}, {50, -30}, {70, 60}});
    p.seg(-3, -6, 3, -6);
}

// One slider of the adjust glyph: a line from -11 to 11 broken by a ring knob of r 3.2.
void drawSlider(Pen &p, float y, float knobX) {
    p.seg(-11, y, knobX - 3.2f, y);
    p.seg(knobX + 3.2f, y, 11, y);
    p.arcAt(knobX, y, 3.2f, 0, 360);
}

} // namespace

void drawGlyph(lv_draw_ctx_t *ctx, Glyph glyph, lv_point_t center, lv_coord_t size, lv_color_t color, lv_coord_t width) {
    if (glyph == Glyph::None || ctx == nullptr)
        return;
    Pen p{};
    p.ctx = ctx;
    p.c = center;
    p.s = size / 24.0f;
    p.width = width;
    lv_draw_line_dsc_init(&p.line);
    p.line.color = color;
    p.line.width = width;
    p.line.round_start = 1;
    p.line.round_end = 1;
    lv_draw_arc_dsc_init(&p.arc);
    p.arc.color = color;
    p.arc.width = width;
    p.arc.rounded = 1;
    lv_draw_rect_dsc_init(&p.dot);
    p.dot.radius = LV_RADIUS_CIRCLE;
    p.dot.bg_color = color;
    p.dot.bg_opa = LV_OPA_COVER;

    // Control glyphs follow the mockups' line art (docs/design/final/html/build.py) in px at size 24.
    switch (glyph) {
    case Glyph::Play: // shifted 2 px right for optical centring (spec 2.3)
        p.poly({{-50, -100}, {120, 0}, {-50, 100}}, true);
        break;
    case Glyph::Stop:
        p.poly({{-90, -90}, {90, -90}, {90, 90}, {-90, 90}}, true);
        break;
    case Glyph::Check:
        p.poly({{-100, 10}, {-30, 80}, {110, -80}});
        break;
    case Glyph::ChevronLeft:
        p.poly({{30, -90}, {-50, 0}, {30, 90}});
        break;
    case Glyph::ChevronRight:
        p.poly({{-30, -90}, {50, 0}, {-30, 90}});
        break;
    case Glyph::ChevronDown:
        p.poly({{-50, -25}, {0, 25}, {50, -25}});
        break;
    case Glyph::Plus:
        p.seg(-8, 0, 8, 0);
        p.seg(0, -8, 0, 8);
        break;
    case Glyph::Minus:
        p.seg(-8, 0, 8, 0);
        break;
    case Glyph::Power:
        p.arcAt(0, 0.5f, 8.5f, 320, 220);
        p.seg(0, -11, 0, -2);
        break;
    case Glyph::Flush: // group head bar with two rows of falling drops
        p.seg(-11, -9, 11, -9);
        for (int i = -1; i <= 1; i++) {
            p.seg(i * 6.0f, -3, i * 6.0f, 0);
            p.seg(i * 6.0f, 5, i * 6.0f, 8);
        }
        break;
    case Glyph::Adjust:
        drawSlider(p, -5, -4);
        drawSlider(p, 5, 5);
        break;
    case Glyph::Save: // arrow down onto a line
        p.seg(0, -10, 0, 4);
        p.poly({{-60, -20}, {0, 40}, {60, -20}});
        p.seg(-10, 10, 10, 10);
        break;
    case Glyph::SaveNew: // plus on a line, with a bar to the right
        p.seg(-9, -4, 3, -4);
        p.seg(-3, -10, -3, 2);
        p.seg(-10, 10, 10, 10);
        p.seg(6, -10, 6, 4);
        break;
    case Glyph::Steam:
        for (int i = -1; i <= 1; i++) {
            const float x = i * 8.0f;
            p.bezier(x, 11, x - 4, 7, x + 4, 4, x, 0);
            p.bezier(x, 0, x - 4, -4, x + 4, -7, x, -11);
        }
        break;
    case Glyph::Restart: // open ring with an arrow corner at the top right
        p.arcAt(0, 0, 10, 17, 336);
        p.poly({{100, -120}, {100, -40}, {20, -40}});
        break;
    case Glyph::Alert:
        p.arcAt(0, 0, 10, 0, 360);
        p.seg(0, -5.3f, 0, 0.7f);
        p.dotAt(0, 4.7f, 1.15f);
        break;
    case Glyph::Scale:
        drawScaleBase(p);
        break;
    case Glyph::ScaleOff:
        drawScaleBase(p);
        p.seg(-9, -9, 9, 9);
        break;
    case Glyph::Cup:
        p.poly({{-90, -60}, {70, -60}, {70, 20}});
        p.arcAt(1, 2, 6, 0, 90);
        p.seg(1, 8, -3, 8);
        p.arcAt(-3, 2, 6, 90, 180);
        p.poly({{-90, 20}, {-90, -60}});
        p.arcAt(7, 0.5f, 3.5f, 270, 90);
        break;
    case Glyph::Portafilter: // side view: basket rim and bowl, handle to the right, spout below
        p.seg(-10, -4, 3, -4);
        p.arcAt(-3.5f, -4, 6.5f, 0, 180);
        p.seg(3, -3, 11, -0.5f);
        p.seg(-3.5f, 4.5f, -3.5f, 7.5f);
        break;
    case Glyph::Hand:
        p.poly({{-50, 85}, {-75, 10}, {-60, -5}, {-35, 20}, {-35, -75}, {-10, -75}, {-10, -10}, {-10, -90},
                {15, -90}, {15, -10}, {15, -75}, {40, -75}, {40, 0}, {40, -45}, {65, -45}, {65, 40}, {40, 85}},
               true);
        break;
    case Glyph::Wifi:
    case Glyph::WifiOff:
        p.arcAt(0, 6.4f, 13, 226, 314);
        p.arcAt(0, 6.8f, 8, 226, 314);
        p.dotAt(0, 5, 1.7f);
        if (glyph == Glyph::WifiOff)
            p.seg(-9, -9, 9, 9);
        break;
    case Glyph::Bluetooth:
        p.poly({{-50, -50}, {50, 45}, {0, 90}, {0, -90}, {50, -45}, {-50, 50}});
        break;
    case Glyph::Update: // download arrow onto a line
        p.seg(0, -9, 0, 3);
        p.poly({{-50, -20}, {0, 30}, {50, -20}});
        p.seg(-8, 8, 8, 8);
        break;
    case Glyph::Water: // drop
        p.bezier(0, -10, -6, -2, -8, 2, -8, 4);
        p.arcAt(0, 4, 8, 0, 180);
        p.bezier(8, 4, 8, 2, 6, -2, 0, -10);
        break;
    case Glyph::Thermometer:
        p.seg(-2.2f, -8, -2.2f, 3);
        p.seg(2.2f, -8, 2.2f, 3);
        p.arcAt(0, -8, 2.2f, 180, 0);
        p.arcAt(0, 6.5f, 4, 300, 240);
        p.dotAt(0, 6.5f, 1.6f);
        break;
    case Glyph::Switch:
        p.seg(-5, -5, 5, -5);
        p.seg(-5, 5, 5, 5);
        p.arcAt(-5, 0, 5, 90, 270);
        p.arcAt(5, 0, 5, 270, 90);
        p.dotAt(5, 0, 2.4f);
        break;
    case Glyph::Battery:
        p.poly({{-95, -50}, {70, -50}, {70, 50}, {-95, 50}}, true);
        p.seg(10, -2, 10, 2);
        p.seg(-6, 0, -3, 0);
        break;
    case Glyph::Clean:
        p.seg(7, -9, 1, 1);
        p.poly({{-60, 10}, {40, 10}, {60, 85}, {-80, 85}}, true);
        p.seg(-3, 5, -4, 8.5f);
        p.seg(1, 5, 1, 8.5f);
        break;
    case Glyph::None:
        break;
    }
}

namespace {

struct IconData {
    Glyph glyph;
    lv_color_t color;
};

void iconEvent(lv_event_t *e) {
    lv_obj_t *obj = lv_event_get_target(e);
    auto *data = static_cast<IconData *>(lv_event_get_user_data(e));
    if (lv_event_get_code(e) == LV_EVENT_DELETE) {
        delete data;
        return;
    }
    if (lv_event_get_code(e) == LV_EVENT_REFR_EXT_DRAW_SIZE) {
        lv_event_set_ext_draw_size(e, 3); // round caps reach past the design box
        return;
    }
    lv_area_t a;
    lv_obj_get_coords(obj, &a);
    const lv_point_t c = {static_cast<lv_coord_t>((a.x1 + a.x2 + 1) / 2), static_cast<lv_coord_t>((a.y1 + a.y2 + 1) / 2)};
    drawGlyph(lv_event_get_draw_ctx(e), data->glyph, c, lv_area_get_height(&a), data->color, 2);
}

} // namespace

lv_obj_t *glyphIcon(lv_obj_t *parent, Glyph glyph, lv_coord_t size, lv_color_t color) {
    lv_obj_t *obj = theme::box(parent);
    lv_obj_set_size(obj, size, size);
    auto *data = new IconData{glyph, color};
    lv_obj_add_event_cb(obj, iconEvent, LV_EVENT_DRAW_MAIN, data);
    lv_obj_add_event_cb(obj, iconEvent, LV_EVENT_DELETE, data);
    lv_obj_add_event_cb(obj, iconEvent, LV_EVENT_REFR_EXT_DRAW_SIZE, data);
    lv_obj_refresh_ext_draw_size(obj);
    lv_obj_set_user_data(obj, data);
    return obj;
}

void setGlyphIcon(lv_obj_t *icon, Glyph glyph, lv_color_t color) {
    if (icon == nullptr)
        return;
    auto *data = static_cast<IconData *>(lv_obj_get_user_data(icon));
    if (data == nullptr || (data->glyph == glyph && lv_color_to32(data->color) == lv_color_to32(color)))
        return;
    data->glyph = glyph;
    data->color = color;
    lv_obj_invalidate(icon);
}

} // namespace anita
