// Design tokens of the "Manometer" panel UI (docs/design/final/spec.md section 2) as LVGL colours, fonts and
// shared styles. Every colour is exactly representable in RGB565, flat and opaque.
#pragma once

#include <lvgl.h>

namespace anita::theme {

// ---- Palette (spec 2.1) ----
constexpr uint32_t PAPER_HEX = 0xF7EFE6;   // ground
constexpr uint32_t PRESS_HEX = 0xE6DBCE;   // pressed fill inside an outline control
constexpr uint32_t INK_HEX = 0x292019;     // text, hero numerals, glyphs, lit ruler
constexpr uint32_t ROAST_HEX = 0x5A493A;   // secondary text, captions, pressure arc
constexpr uint32_t HAZE_HEX = 0x8C7D6B;    // units only
constexpr uint32_t GRAD_HEX = 0xCEBEAD;    // arc tracks, unlit ruler, separators, disabled
constexpr uint32_t SCALE_HEX = 0xAD9A84;   // printed graduations, secondary rings
constexpr uint32_t CARAMEL_HEX = 0xAD7942; // temperature arc, profile curve
constexpr uint32_t RUST_HEX = 0x8C3D21;    // "the mark": setpoint, selection, primary ring, faults
constexpr uint32_t CREAM_HEX = 0xF7E7D6;   // logo bean only

inline const lv_color_t PAPER = lv_color_hex(PAPER_HEX);
inline const lv_color_t PRESS = lv_color_hex(PRESS_HEX);
inline const lv_color_t INK = lv_color_hex(INK_HEX);
inline const lv_color_t ROAST = lv_color_hex(ROAST_HEX);
inline const lv_color_t HAZE = lv_color_hex(HAZE_HEX);
inline const lv_color_t GRAD = lv_color_hex(GRAD_HEX);
inline const lv_color_t SCALE = lv_color_hex(SCALE_HEX);
inline const lv_color_t CARAMEL = lv_color_hex(CARAMEL_HEX);
inline const lv_color_t RUST = lv_color_hex(RUST_HEX);
inline const lv_color_t CREAM = lv_color_hex(CREAM_HEX);

// ---- Fonts (spec 2.2 / 6). Digit glyphs sit in fixed cells (scripts/anita_font_cells.py). ----
// hero 112 and pair 92 only hold "0-9 . : -" and space; unit 32 only "s g b a r C ° % / A M P m l".
inline const lv_font_t *const FONT_HERO = &am_fraunces_112;
inline const lv_font_t *const FONT_PAIR = &am_fraunces_92;
inline const lv_font_t *const FONT_TITLE = &am_fraunces_34;
inline const lv_font_t *const FONT_FIGURE = &am_fraunces_26;
inline const lv_font_t *const FONT_STATE = &am_nunito_22;
inline const lv_font_t *const FONT_LABEL = &am_nunito_18;
inline const lv_font_t *const FONT_UNIT = &am_nunito_32u;

// ---- Geometry (spec 2.3 / 2.4) ----
constexpr lv_coord_t SCREEN_SIZE = 480;
constexpr lv_coord_t CENTER = 240;
constexpr lv_coord_t CONTENT_RADIUS = 200; // text must stay inside

constexpr lv_coord_t PRIMARY_D = 76;
constexpr lv_coord_t SECONDARY_D = 56;
constexpr lv_coord_t SMALL_D = 44;
constexpr lv_coord_t PRIMARY_EXT = 6;    // 76 + 2 * 6 = 88 px hit area
constexpr lv_coord_t SECONDARY_EXT = 16; // 56 + 2 * 16 = 88
constexpr lv_coord_t SMALL_EXT = 22;     // 44 + 2 * 22 = 88
constexpr lv_coord_t ROW_PITCH = 60;     // menu and picker rows

constexpr uint32_t PRESS_FADE_MS = 120; // pressed fill fades out, appears instantly

// ---- Shared styles, valid after init() ----
struct Styles {
    lv_style_t screen;  // paper ground, no border, no scroll
    lv_style_t hero;    // Fraunces 112 ink
    lv_style_t pair;    // Fraunces 92 ink
    lv_style_t title;   // Fraunces 34 ink, line 38
    lv_style_t figure;  // Fraunces 26 roast, line 30
    lv_style_t state;   // Nunito 600 22 roast, line 28
    lv_style_t label;   // Nunito 600 18 roast, line 24
    lv_style_t unit;    // Nunito 600 32 haze
    lv_style_t ringPrimary;   // 2 px rust ring, paper fill
    lv_style_t ringSecondary; // 1.5 px (2 px on the panel) scale ring
    lv_style_t ringDisabled;  // grad ring
    lv_style_t pressed;       // press fill, applied in LV_STATE_PRESSED
    lv_style_t hit;           // invisible clickable area (no bg, no border)
};

// Installs an empty LVGL theme (objects start unstyled, no default-theme transitions or grow-on-press)
// and builds the shared styles. Call once before creating any screen.
void init();
const Styles &styles();

// Plain container: no style at all, not scrollable, not clickable. The base for every widget.
lv_obj_t *box(lv_obj_t *parent);

// Label with one of the text styles above. With maxWidth > 0 it is one line, and setText() cuts text wider than
// maxWidth with an ellipsis (set the text with setText / setTextFmt, not lv_label_set_text).
lv_obj_t *label(lv_obj_t *parent, const lv_style_t *style, const char *text = "", lv_coord_t maxWidth = 0);

// Sets the text only when it differs, so unchanged labels never invalidate (spec 7: skip redraws).
void setText(lv_obj_t *label, const char *text);
// printf-style variant of setText.
void setTextFmt(lv_obj_t *label, const char *fmt, ...) LV_FORMAT_ATTRIBUTE(2, 3);

// Centres a label horizontally on x (default the screen centre) with its text box top at y.
void placeCentered(lv_obj_t *obj, lv_coord_t top, lv_coord_t centerX = CENTER);

// Shows or hides an object only on change.
void setVisible(lv_obj_t *obj, bool visible);

} // namespace anita::theme
