#include "theme.h"

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>

namespace anita::theme {

namespace {
lv_theme_t g_theme;
bool g_initialized = false;
} // namespace

void init() {
    if (g_initialized)
        return;
    g_initialized = true;
    // Empty theme: new objects start unstyled, so the default theme's accents, scrollbars and transitions never
    // reach this UI.
    memset(&g_theme, 0, sizeof(g_theme));
    g_theme.disp = lv_disp_get_default();
    g_theme.color_primary = CREAM;
    g_theme.color_secondary = LATTE;
    g_theme.font_small = FONT_N18;
    g_theme.font_normal = FONT_N18;
    g_theme.font_large = FONT_N22;
    lv_disp_set_theme(lv_disp_get_default(), &g_theme);
    lv_disp_set_bg_color(lv_disp_get_default(), lv_color_black());
    lv_disp_set_bg_opa(lv_disp_get_default(), LV_OPA_COVER);
}

lv_obj_t *box(lv_obj_t *parent) {
    lv_obj_t *obj = lv_obj_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_CLICK_FOCUSABLE |
                               LV_OBJ_FLAG_SCROLL_ON_FOCUS);
    return obj;
}

namespace {

constexpr const char *ELLIPSIS = "\xE2\x80\xA6"; // U+2026, in every text font
constexpr size_t FIT_BUF = 200;

lv_coord_t lineWidth(const lv_font_t *font, lv_coord_t letterSpace, const char *text) {
    lv_point_t size;
    lv_txt_get_size(&size, text, font, letterSpace, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
    return size.x;
}

// One-line fit for labels with a max width: text that is too wide is cut at a character boundary and ends in
// an ellipsis. Done here rather than with LV_LABEL_LONG_DOT, which only cuts labels of a fixed size and writes the
// dots into the label's own text (so the "only on change" check would fail on every update).
const char *fitText(lv_obj_t *label, const char *text, char (&buf)[FIT_BUF]) {
    const lv_coord_t maxWidth = lv_obj_get_style_max_width(label, LV_PART_MAIN);
    if (maxWidth >= LV_COORD_MAX || maxWidth <= 0)
        return text;
    const lv_font_t *font = lv_obj_get_style_text_font(label, LV_PART_MAIN);
    const lv_coord_t space = lv_obj_get_style_text_letter_space(label, LV_PART_MAIN);
    if (lineWidth(font, space, text) <= maxWidth)
        return text;
    size_t len = strnlen(text, FIT_BUF - 4);
    while (len > 0) {
        // Step back one UTF-8 character, then drop trailing spaces and commas before the ellipsis.
        do {
            len--;
        } while (len > 0 && (static_cast<uint8_t>(text[len]) & 0xC0) == 0x80);
        size_t end = len;
        while (end > 0 && (text[end - 1] == ' ' || text[end - 1] == ','))
            end--;
        memcpy(buf, text, end);
        strcpy(buf + end, ELLIPSIS);
        if (lineWidth(font, space, buf) <= maxWidth)
            return buf;
    }
    strcpy(buf, ELLIPSIS);
    return buf;
}

// Labels with a max width keep the last requested (uncut) text in their user data, so an unchanged text is
// recognised without measuring it again (fitText measures on every call, once per dropped character when cutting).
void freeSourceCb(lv_event_t *e) {
    lv_obj_t *obj = lv_event_get_target(e);
    lv_mem_free(lv_obj_get_user_data(obj));
    lv_obj_set_user_data(obj, nullptr);
}

void rememberSource(lv_obj_t *label, const char *text) {
    lv_mem_free(lv_obj_get_user_data(label));
    const size_t len = strlen(text) + 1;
    auto *copy = static_cast<char *>(lv_mem_alloc(len));
    if (copy != nullptr)
        memcpy(copy, text, len);
    lv_obj_set_user_data(label, copy);
}

} // namespace

lv_obj_t *label(lv_obj_t *parent, const lv_font_t *font, lv_color_t color, const char *text, lv_coord_t maxWidth) {
    lv_obj_t *obj = lv_label_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_set_style_text_font(obj, font, LV_PART_MAIN);
    lv_obj_set_style_text_color(obj, color, LV_PART_MAIN);
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    if (maxWidth > 0) {
        lv_label_set_long_mode(obj, LV_LABEL_LONG_CLIP);
        lv_obj_set_style_max_width(obj, maxWidth, LV_PART_MAIN);
        lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
        lv_obj_add_event_cb(obj, freeSourceCb, LV_EVENT_DELETE, nullptr);
    }
    lv_label_set_text(obj, "");
    setText(obj, text);
    return obj;
}

void setText(lv_obj_t *label, const char *text) {
    if (label == nullptr || text == nullptr)
        return;
    const bool fitted = lv_obj_get_style_max_width(label, LV_PART_MAIN) < LV_COORD_MAX;
    if (fitted) {
        const auto *source = static_cast<const char *>(lv_obj_get_user_data(label));
        if (source != nullptr && strcmp(source, text) == 0)
            return;
        rememberSource(label, text);
    }
    char buf[FIT_BUF];
    text = fitText(label, text, buf);
    const char *current = lv_label_get_text(label);
    if (current != nullptr && strcmp(current, text) == 0)
        return;
    lv_label_set_text(label, text);
}

void setTextFmt(lv_obj_t *label, const char *fmt, ...) {
    char buf[160];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    setText(label, buf);
}

void setTextColor(lv_obj_t *obj, lv_color_t color) {
    if (obj == nullptr || lv_color_to32(lv_obj_get_style_text_color(obj, LV_PART_MAIN)) == lv_color_to32(color))
        return;
    lv_obj_set_style_text_color(obj, color, LV_PART_MAIN);
}

void setOpa(lv_obj_t *obj, lv_opa_t value) {
    if (obj == nullptr)
        return;
    // Labels fade with text_opa; LVGL 8 renders a whole-object opa through a layer, which is slow here.
    if (lv_obj_check_type(obj, &lv_label_class)) {
        // LVGL 8.4's letter renderer applies a label's opacity twice (in its coverage table and again when it
        // blends, lv_draw_sw_letter.c), so the square root gives the opacity asked for.
        if (value < LV_OPA_MAX)
            value = static_cast<lv_opa_t>(sqrtf(value / 255.0f) * 255.0f + 0.5f);
        if (lv_obj_get_style_text_opa(obj, LV_PART_MAIN) != value)
            lv_obj_set_style_text_opa(obj, value, LV_PART_MAIN);
        return;
    }
    if (lv_obj_get_style_opa(obj, LV_PART_MAIN) != value)
        lv_obj_set_style_opa(obj, value, LV_PART_MAIN);
}

lv_coord_t ascent(const lv_font_t *font) { return font->line_height - font->base_line; }

lv_coord_t textWidth(const lv_font_t *font, const char *text) { return lineWidth(font, 0, text); }

void placeBaseline(lv_obj_t *obj, lv_coord_t cx, lv_coord_t baseline) {
    const lv_font_t *font = lv_obj_get_style_text_font(obj, LV_PART_MAIN);
    const lv_coord_t x = cx - CENTER, y = baseline - ascent(font);
    if (lv_obj_get_style_align(obj, LV_PART_MAIN) == LV_ALIGN_TOP_MID && lv_obj_get_style_x(obj, LV_PART_MAIN) == x &&
        lv_obj_get_style_y(obj, LV_PART_MAIN) == y)
        return;
    lv_obj_align(obj, LV_ALIGN_TOP_MID, x, y);
}

void placeBaselineLeft(lv_obj_t *obj, lv_coord_t x, lv_coord_t baseline) {
    const lv_font_t *font = lv_obj_get_style_text_font(obj, LV_PART_MAIN);
    setPos(obj, x, baseline - ascent(font));
}

void setPos(lv_obj_t *obj, lv_coord_t x, lv_coord_t y) {
    if (lv_obj_get_style_x(obj, LV_PART_MAIN) != x || lv_obj_get_style_y(obj, LV_PART_MAIN) != y)
        lv_obj_set_pos(obj, x, y);
}

void setWidth(lv_obj_t *obj, lv_coord_t w) {
    if (lv_obj_get_style_width(obj, LV_PART_MAIN) != w)
        lv_obj_set_width(obj, w);
}

void setSize(lv_obj_t *obj, lv_coord_t w, lv_coord_t h) {
    if (lv_obj_get_style_width(obj, LV_PART_MAIN) != w || lv_obj_get_style_height(obj, LV_PART_MAIN) != h)
        lv_obj_set_size(obj, w, h);
}

void setBg(lv_obj_t *obj, lv_color_t color, lv_opa_t value) {
    if (lv_color_to32(lv_obj_get_style_bg_color(obj, LV_PART_MAIN)) != lv_color_to32(color))
        lv_obj_set_style_bg_color(obj, color, LV_PART_MAIN);
    if (lv_obj_get_style_bg_opa(obj, LV_PART_MAIN) != value)
        lv_obj_set_style_bg_opa(obj, value, LV_PART_MAIN);
}

void setVisible(lv_obj_t *obj, bool visible) {
    if (obj == nullptr)
        return;
    const bool hidden = lv_obj_has_flag(obj, LV_OBJ_FLAG_HIDDEN);
    if (hidden == !visible)
        return;
    if (visible)
        lv_obj_clear_flag(obj, LV_OBJ_FLAG_HIDDEN);
    else
        lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
}

void markHitArea(lv_obj_t *obj) { lv_obj_add_flag(obj, LV_OBJ_FLAG_USER_1); }

bool isHitArea(const lv_obj_t *obj) { return lv_obj_has_flag(obj, LV_OBJ_FLAG_USER_1); }

} // namespace anita::theme
