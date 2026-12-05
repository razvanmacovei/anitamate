#include "theme.h"

#include <cstdarg>
#include <cstdio>
#include <cstring>

namespace anita::theme {

namespace {

Styles g_styles;
lv_theme_t g_theme;
bool g_initialized = false;

const lv_style_prop_t PRESS_PROPS[] = {LV_STYLE_BG_COLOR, LV_STYLE_BG_OPA, LV_STYLE_PROP_INV};
lv_style_transition_dsc_t g_pressOut; // pressed -> default: 120 ms ease out
lv_style_transition_dsc_t g_pressIn;  // default -> pressed: instant

void textStyle(lv_style_t *style, const lv_font_t *font, lv_color_t color, lv_coord_t lineHeight) {
    lv_style_init(style);
    lv_style_set_text_font(style, font);
    lv_style_set_text_color(style, color);
    lv_style_set_text_opa(style, LV_OPA_COVER);
    if (lineHeight > 0)
        lv_style_set_text_line_space(style, lineHeight - lv_font_get_line_height(font));
}

void ringStyle(lv_style_t *style, lv_color_t color, lv_coord_t width) {
    lv_style_init(style);
    lv_style_set_radius(style, LV_RADIUS_CIRCLE);
    lv_style_set_bg_color(style, PAPER);
    lv_style_set_bg_opa(style, LV_OPA_COVER);
    lv_style_set_border_color(style, color);
    lv_style_set_border_width(style, width);
    lv_style_set_border_opa(style, LV_OPA_COVER);
    lv_style_set_transition(style, &g_pressOut);
}

} // namespace

void init() {
    if (g_initialized)
        return;
    g_initialized = true;

    // Empty theme: lv_theme_apply() strips every style from new objects and adds nothing back, so the default
    // theme's blue accents, scrollbars, grow-on-press and transitions never reach this UI.
    memset(&g_theme, 0, sizeof(g_theme));
    g_theme.disp = lv_disp_get_default();
    g_theme.color_primary = RUST;
    g_theme.color_secondary = ROAST;
    g_theme.font_small = FONT_LABEL;
    g_theme.font_normal = FONT_LABEL;
    g_theme.font_large = FONT_STATE;
    lv_disp_set_theme(lv_disp_get_default(), &g_theme);
    lv_disp_set_bg_color(lv_disp_get_default(), PAPER);
    lv_disp_set_bg_opa(lv_disp_get_default(), LV_OPA_COVER);

    lv_style_transition_dsc_init(&g_pressOut, PRESS_PROPS, lv_anim_path_ease_out, PRESS_FADE_MS, 0, nullptr);
    lv_style_transition_dsc_init(&g_pressIn, PRESS_PROPS, lv_anim_path_linear, 0, 0, nullptr);

    Styles &s = g_styles;
    lv_style_init(&s.screen);
    lv_style_set_bg_color(&s.screen, PAPER);
    lv_style_set_bg_opa(&s.screen, LV_OPA_COVER);
    lv_style_set_border_width(&s.screen, 0);
    lv_style_set_pad_all(&s.screen, 0);

    textStyle(&s.hero, FONT_HERO, INK, 0);
    textStyle(&s.pair, FONT_PAIR, INK, 0);
    textStyle(&s.title, FONT_TITLE, INK, 38);
    textStyle(&s.figure, FONT_FIGURE, ROAST, 30);
    textStyle(&s.state, FONT_STATE, ROAST, 28);
    textStyle(&s.label, FONT_LABEL, ROAST, 24);
    textStyle(&s.unit, FONT_UNIT, HAZE, 0);

    ringStyle(&s.ringPrimary, RUST, 2);
    ringStyle(&s.ringSecondary, SCALE, 2); // spec says 1.5 px; LVGL borders are whole pixels
    ringStyle(&s.ringDisabled, GRAD, 2);

    lv_style_init(&s.pressed);
    lv_style_set_bg_color(&s.pressed, PRESS);
    lv_style_set_bg_opa(&s.pressed, LV_OPA_COVER);
    lv_style_set_transition(&s.pressed, &g_pressIn);

    lv_style_init(&s.hit);
    lv_style_set_bg_opa(&s.hit, LV_OPA_TRANSP);
    lv_style_set_border_width(&s.hit, 0);
    lv_style_set_pad_all(&s.hit, 0);
}

const Styles &styles() { return g_styles; }

lv_obj_t *box(lv_obj_t *parent) {
    lv_obj_t *obj = lv_obj_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_CLICK_FOCUSABLE);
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

lv_obj_t *label(lv_obj_t *parent, const lv_style_t *style, const char *text, lv_coord_t maxWidth) {
    lv_obj_t *obj = lv_label_create(parent);
    lv_obj_add_style(obj, const_cast<lv_style_t *>(style), LV_PART_MAIN);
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

void placeCentered(lv_obj_t *obj, lv_coord_t top, lv_coord_t centerX) {
    lv_obj_align(obj, LV_ALIGN_TOP_MID, centerX - CENTER, top);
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

} // namespace anita::theme
