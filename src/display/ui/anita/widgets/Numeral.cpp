#include "Numeral.h"

#include "../theme.h"
#include <cstring>

namespace anita {

namespace {

// Nominal em size of the theme fonts (lv_font_t only knows the line height of the glyphs it holds).
lv_coord_t emOf(const lv_font_t *font) {
    if (font == theme::FONT_HERO)
        return 112;
    if (font == theme::FONT_PAIR)
        return 92;
    if (font == theme::FONT_TITLE)
        return 34;
    if (font == theme::FONT_FIGURE)
        return 26;
    if (font == theme::FONT_STATE)
        return 22;
    if (font == theme::FONT_UNIT)
        return 32;
    if (font == theme::FONT_LABEL)
        return 18;
    return lv_font_get_line_height(font);
}

lv_coord_t textWidth(lv_obj_t *label) {
    const char *text = lv_label_get_text(label);
    if (text == nullptr || text[0] == '\0')
        return 0;
    lv_point_t size;
    lv_txt_get_size(&size, text, lv_obj_get_style_text_font(label, LV_PART_MAIN), 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
    return size.x;
}

// Distance from the top of a label's text box to its baseline.
lv_coord_t ascent(const lv_font_t *font) { return font->line_height - font->base_line; }

} // namespace

lv_coord_t unitGap(const lv_font_t *unitFont) { return (emOf(unitFont) * 14 + 50) / 100; }

void Numeral::create(lv_obj_t *parent, const lv_style_t *valueStyle, const lv_style_t *unitStyle, lv_coord_t centerX,
                     lv_coord_t top) {
    box_ = theme::box(parent);
    value_ = theme::label(box_, valueStyle, "");
    unit_ = theme::label(box_, unitStyle, "");
    centerX_ = centerX;
    top_ = top;
    layout();
}

void Numeral::set(const char *value, const char *unit) {
    const char *oldValue = lv_label_get_text(value_);
    const char *oldUnit = lv_label_get_text(unit_);
    if (unit == nullptr)
        unit = "";
    if (strcmp(oldValue, value) == 0 && strcmp(oldUnit, unit) == 0)
        return;
    const bool unitChanged = strcmp(oldUnit, unit) != 0;
    theme::setText(value_, value);
    theme::setText(unit_, unit);
    // Digits sit in fixed cells: the group only moves when its width or the unit changes.
    const lv_coord_t wu = textWidth(unit_);
    const lv_coord_t gap = wu > 0 ? unitGap(lv_obj_get_style_text_font(unit_, LV_PART_MAIN)) : 0;
    if (unitChanged || textWidth(value_) + gap + wu != width_)
        layout();
}

void Numeral::setPos(lv_coord_t centerX, lv_coord_t top) {
    centerX_ = centerX;
    top_ = top;
    layout();
}

void Numeral::setVisible(bool visible) { theme::setVisible(box_, visible); }

void Numeral::setColor(lv_color_t valueColor) { lv_obj_set_style_text_color(value_, valueColor, LV_PART_MAIN); }

lv_coord_t Numeral::height() const { return lv_obj_get_height(box_); }

void Numeral::layout() {
    const lv_font_t *vf = lv_obj_get_style_text_font(value_, LV_PART_MAIN);
    const lv_font_t *uf = lv_obj_get_style_text_font(unit_, LV_PART_MAIN);
    const lv_coord_t wv = textWidth(value_);
    const lv_coord_t wu = textWidth(unit_);
    const lv_coord_t gap = wu > 0 ? unitGap(uf) : 0;

    lv_coord_t yv = 0;
    lv_coord_t yu = ascent(vf) - ascent(uf);
    if (yu < 0) {
        yv = -yu;
        yu = 0;
    }
    const lv_coord_t h = LV_MAX(yv + vf->line_height, yu + uf->line_height);
    width_ = wv + gap + wu;

    lv_obj_set_pos(value_, 0, yv);
    lv_obj_set_pos(unit_, wv + gap, yu);
    lv_obj_set_size(box_, LV_MAX(1, width_), h);
    lv_obj_set_pos(box_, centerX_ - width_ / 2, top_ - yv);
}

void Pair::create(lv_obj_t *parent, lv_coord_t top, const lv_style_t *valueStyle) {
    const theme::Styles &s = theme::styles();
    const lv_style_t *vs = valueStyle != nullptr ? valueStyle : &s.pair;
    top_ = top;
    left.create(parent, vs, &s.unit, 240, top);
    right.create(parent, vs, &s.unit, 240, top);
    const lv_font_t *font = lv_obj_get_style_text_font(left.valueLabel(), LV_PART_MAIN);
    const lv_coord_t em = emOf(font);
    gap_ = (em * 32 + 50) / 100;
    separator_ = theme::box(parent);
    lv_obj_set_style_bg_color(separator_, theme::SCALE, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(separator_, LV_OPA_COVER, LV_PART_MAIN);
    const lv_coord_t sepH = (em * 60 + 50) / 100;
    lv_obj_set_size(separator_, 2, sepH);
    // Centre the separator on the digits (the cap height is about 0.72 em, above the baseline).
    const lv_coord_t baseline = top + ascent(font);
    lv_obj_set_y(separator_, baseline - (em * 72 / 100) / 2 - sepH / 2);
    layout();
}

void Pair::set(const char *leftValue, const char *leftUnit, const char *rightValue, const char *rightUnit) {
    const lv_coord_t wl = left.width();
    const lv_coord_t wr = right.width();
    left.set(leftValue, leftUnit);
    right.set(rightValue != nullptr ? rightValue : "", rightUnit);
    if (left.width() != wl || right.width() != wr)
        layout();
}

void Pair::setRightVisible(bool visible) {
    if (visible == rightVisible_)
        return;
    rightVisible_ = visible;
    layout();
}

void Pair::setVisible(bool visible) {
    left.setVisible(visible);
    right.setVisible(visible && rightVisible_);
    theme::setVisible(separator_, visible && rightVisible_);
}

lv_coord_t Pair::width() const { return rightVisible_ ? left.width() + 2 * gap_ + 2 + right.width() : left.width(); }

void Pair::layout() {
    right.setVisible(rightVisible_);
    theme::setVisible(separator_, rightVisible_);
    if (!rightVisible_) {
        left.setPos(240, top_);
        return;
    }
    const lv_coord_t total = width();
    const lv_coord_t x0 = 240 - total / 2;
    left.setPos(x0 + left.width() / 2, top_);
    lv_obj_set_x(separator_, x0 + left.width() + gap_);
    right.setPos(x0 + left.width() + 2 * gap_ + 2 + right.width() / 2, top_);
}

} // namespace anita
