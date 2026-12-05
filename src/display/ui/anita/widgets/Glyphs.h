// Line-art glyphs of the panel (spec 2.3: 2 px strokes, round caps and joins), drawn with lv_draw_line /
// lv_draw_arc in a draw callback instead of bitmaps. Every glyph is designed in a 24 x 24 box centred on
// (0, 0) and scaled to the requested size.
#pragma once

#include <lvgl.h>

namespace anita {

enum class Glyph : uint8_t {
    None,
    Play,
    Stop,
    Check,
    ChevronLeft, // back
    ChevronRight,
    ChevronDown, // small chevron after the profile name
    Plus,
    Minus,
    Power,
    Flush,   // group head with falling drops
    Adjust,  // two sliders
    Save,
    SaveNew,
    Steam,   // three strands
    Restart,
    Alert,   // "!" in a ring
    Scale,
    Cup,
    Portafilter,
    Hand,
    Wifi,
    WifiOff,
    Bluetooth,
    Update,
    Water,       // drop
    Thermometer,
    Switch,      // steam switch
    Battery,
    ScaleOff,
    Clean,
};

// Draws glyph centred on center, size px tall (24 = design size), stroke width px.
void drawGlyph(lv_draw_ctx_t *ctx, Glyph glyph, lv_point_t center, lv_coord_t size, lv_color_t color,
               lv_coord_t width = 2);

// A small non-clickable object that draws one glyph (status slot icons, scale line icon, warning rows).
// The object is size x size; recolour or swap with setGlyphIcon().
lv_obj_t *glyphIcon(lv_obj_t *parent, Glyph glyph, lv_coord_t size, lv_color_t color);
void setGlyphIcon(lv_obj_t *icon, Glyph glyph, lv_color_t color);

} // namespace anita
