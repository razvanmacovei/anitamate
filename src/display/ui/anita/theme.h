// Design tokens of the v3 "Copper, minimal" panel UI (docs/design/v2/spec.md v3.1, palette 1.1): copper ground,
// cream type, one honey accent, Fraunces Soft numerals and Nunito Regular words. Nothing bold, nothing outlined.
#pragma once

#include <lvgl.h>

namespace anita::theme {

// ---- Palette (spec 1.1) ----
// The ground on the panel is deeper and more saturated than the web's (#8C4A2C, #84432A, #6A3018, #5A2813): the
// T-RGB's IPS shows mid copper paler than a computer screen does. Chosen on the panel by the owner (round 12).
constexpr uint32_t COPPER_HEX = 0x8A3212; // centre of the ground gradient
constexpr uint32_t GROUND_HEX = 0x822D11; // 60% radius, flat fallback
constexpr uint32_t RIM_HEX = 0x69200A;    // edge of the ground
constexpr uint32_t DEEP_HEX = 0x591B08;   // glyphs on solid cream, QR modules
constexpr uint32_t CREAM_HEX = 0xF6E8D8;  // text, numerals, arcs, the solid disc
constexpr uint32_t LATTE_HEX = 0xF0DCC8;  // secondary text, units
constexpr uint32_t HONEY_HEX = 0xF8D38A;  // "moving toward a target", warnings
constexpr uint32_t SAGE_HEX = 0xCDE3B2;   // in the window, "Ready" dot
constexpr uint32_t CORAL_HEX = 0xFFC3B0;  // after the window

inline const lv_color_t COPPER = lv_color_hex(COPPER_HEX);
inline const lv_color_t GROUND = lv_color_hex(GROUND_HEX);
inline const lv_color_t RIM = lv_color_hex(RIM_HEX);
inline const lv_color_t DEEP = lv_color_hex(DEEP_HEX);
inline const lv_color_t CREAM = lv_color_hex(CREAM_HEX);
inline const lv_color_t LATTE = lv_color_hex(LATTE_HEX);
inline const lv_color_t HONEY = lv_color_hex(HONEY_HEX);
inline const lv_color_t SAGE = lv_color_hex(SAGE_HEX);
inline const lv_color_t CORAL = lv_color_hex(CORAL_HEX);

// Opacity helper: a fraction 0..1 as lv_opa_t.
constexpr lv_opa_t opa(float f) { return static_cast<lv_opa_t>(f <= 0 ? 0 : f >= 1 ? 255 : f * 255 + 0.5f); }

// ---- Fonts (spec v3.1). Fraunces digits sit in fixed cells (scripts/anita_font_cells.py). ----
inline const lv_font_t *const FONT_HERO = &am_fraunces_120; // "0-9 : . -" space
inline const lv_font_t *const FONT_CLOCK = &am_fraunces_92; // the always-on clock
inline const lv_font_t *const FONT_PAIR = &am_fraunces_64;  // "27 s | 31.0 g"
inline const lv_font_t *const FONT_PERCENT = &am_fraunces_36;
inline const lv_font_t *const FONT_BRAND = &am_fraunces_32; // "AnitaMate" only
inline const lv_font_t *const FONT_N30 = &am_nunito_30;     // profile picker name
inline const lv_font_t *const FONT_N22 = &am_nunito_22;     // profile name, screen word
inline const lv_font_t *const FONT_N20 = &am_nunito_20;     // the line under the hero, pair units
inline const lv_font_t *const FONT_N18 = &am_nunito_18;     // top line, menu clock, small words
inline const lv_font_t *const FONT_N16 = &am_nunito_16;     // menu labels, chart labels
inline const lv_font_t *const FONT_UNIT = &am_nunito_28u;   // "g s ~" after the hero
// Kept for env:display-anim-bench (src/display/ui/anita/bench/).
inline const lv_font_t *const FONT_STATE = FONT_N22;

// ---- Layout grammar (spec v3.1): every screen uses the same few lines ----
constexpr lv_coord_t SCREEN_SIZE = 480;
constexpr lv_coord_t CENTER = 240;
constexpr lv_coord_t STATUS_Y = 42;  // status row glyph centres
constexpr lv_coord_t TOP_Y = 80;     // top line baseline
constexpr lv_coord_t NAME_Y = 152;   // profile name / screen word baseline
constexpr lv_coord_t HERO_Y = 272;   // hero baseline
constexpr lv_coord_t LINE_Y = 316;   // the line under the hero
constexpr lv_coord_t PAIR_Y = 328;   // shot pair baseline
constexpr lv_coord_t DISC_Y = 394;   // the one disc
constexpr lv_coord_t HANDLE_Y = 454; // back handle
constexpr lv_coord_t SIDE_LX = 54, SIDE_RX = 426, SIDE_Y = 228;

// ---- Helpers ----
// Installs an empty LVGL theme (objects start unstyled) and the display background. Call once.
void init();

// Plain container: no style, not scrollable, not clickable.
lv_obj_t *box(lv_obj_t *parent);

// A one-line label in font/colour. With maxWidth > 0 setText() cuts wider text with an ellipsis.
lv_obj_t *label(lv_obj_t *parent, const lv_font_t *font, lv_color_t color, const char *text = "", lv_coord_t maxWidth = 0);

// Sets the text only when it differs, so unchanged labels never invalidate.
void setText(lv_obj_t *label, const char *text);
void setTextFmt(lv_obj_t *label, const char *fmt, ...) LV_FORMAT_ATTRIBUTE(2, 3);
// Colour and opacity only on change.
void setTextColor(lv_obj_t *obj, lv_color_t color);
void setOpa(lv_obj_t *obj, lv_opa_t opa);

// The ascent (baseline offset from the top of the line box) of a font.
lv_coord_t ascent(const lv_font_t *font);
// Width of a one-line text.
lv_coord_t textWidth(const lv_font_t *font, const char *text);
// Places a label so its text baseline is at y, horizontally centred on cx (or starting at x for placeLeft).
void placeBaseline(lv_obj_t *label, lv_coord_t cx, lv_coord_t baseline);
void placeBaselineLeft(lv_obj_t *label, lv_coord_t x, lv_coord_t baseline);

// Position, size and background only on change: LVGL 8 invalidates and re-lays out on every style write, even with
// the same value, which on this board costs a redraw of the object (and of the Bloom under it) every render.
void setPos(lv_obj_t *obj, lv_coord_t x, lv_coord_t y);
void setWidth(lv_obj_t *obj, lv_coord_t w);
void setSize(lv_obj_t *obj, lv_coord_t w, lv_coord_t h);
void setBg(lv_obj_t *obj, lv_color_t color, lv_opa_t opa = LV_OPA_COVER);

// Shows or hides an object only on change.
void setVisible(lv_obj_t *obj, bool visible);

// Marks an object as a pure touch target (draws nothing): the Bloom never protects it.
void markHitArea(lv_obj_t *obj);
bool isHitArea(const lv_obj_t *obj);

} // namespace anita::theme
