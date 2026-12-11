// Small anti-aliased painters that write straight into an LVGL draw context (no LVGL masks, which cost
// milliseconds per call on this board because the mask cache and draw buffer live in PSRAM), and the v3 hairline
// icon set (docs/design/v2 prototype, IC{}): every icon is a 24 x 24 design drawn as one union of strokes, dots and
// fills, so a translucent icon has no darker joints.
#pragma once

#include <lvgl.h>

namespace anita {

enum class Icon : uint8_t {
    None,
    Wifi,
    Bluetooth,
    Slash,
    CupTop,
    Jug,
    Water,
    Flush,
    Grind,
    Info,
    Power,
    ChevronLeft,
    ChevronRight,
    Minus,
    Plus,
    Check,
    Alert,
    Play,
    StopLine,
    Restart,
    Up,
    Down,
    Close,
    Update,
    Gear,
    Count
};

// Draws icon centred on (cx, cy), size px for the 24 grid, stroke px wide (on screen), colour at opa.
void paintIcon(lv_draw_ctx_t *ctx, Icon icon, float cx, float cy, float size, float stroke, lv_color_t color, lv_opa_t opa);

// Filled circle.
void paintDisc(lv_draw_ctx_t *ctx, float cx, float cy, float r, lv_color_t color, lv_opa_t opa);
// Ring of width w centred on radius r.
void paintRing(lv_draw_ctx_t *ctx, float cx, float cy, float r, float w, lv_color_t color, lv_opa_t opa);
// Straight line with round caps.
void paintLine(lv_draw_ctx_t *ctx, float x0, float y0, float x1, float y1, float w, lv_color_t color, lv_opa_t opa);
// Ring segment (angles in degrees, 0 at 3 o'clock, clockwise; any span), round caps optional.
void paintArc(lv_draw_ctx_t *ctx, float cx, float cy, float r, float w, float a0, float a1, lv_color_t color, lv_opa_t opa,
              bool round);
// Rounded rectangle fill (capsule when radius = h / 2).
void paintRoundRect(lv_draw_ctx_t *ctx, float x, float y, float w, float h, float radius, lv_color_t color, lv_opa_t opa);

// A non-clickable object that draws one icon at its centre (size x size box, plus a 2 px margin).
lv_obj_t *iconObj(lv_obj_t *parent, Icon icon, lv_coord_t size, lv_color_t color, float stroke = 1.6f, lv_opa_t opa = LV_OPA_COVER);
// Changes an icon object only when something differs.
void setIcon(lv_obj_t *obj, Icon icon, lv_color_t color, lv_opa_t opa = LV_OPA_COVER);
// Centres an icon object on (cx, cy).
void placeIcon(lv_obj_t *obj, lv_coord_t cx, lv_coord_t cy);

} // namespace anita
