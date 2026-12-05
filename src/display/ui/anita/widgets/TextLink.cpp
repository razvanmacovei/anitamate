#include "TextLink.h"

#include "../theme.h"
#include <cstdint>
#include <cstring>

namespace anita {

namespace {

constexpr lv_coord_t HIT_W = 88;
constexpr lv_coord_t HIT_H = 60;
constexpr lv_coord_t WORD_HIT_ABOVE = 6; // word hit areas reach this far above the text top
constexpr lv_coord_t UNDERLINE_OFFSET = 4;
constexpr lv_coord_t WORD_GAP = 40;
constexpr lv_coord_t INDEX_W = 18;

lv_coord_t textWidth(lv_obj_t *label) {
    lv_point_t size;
    lv_txt_get_size(&size, lv_label_get_text(label), lv_obj_get_style_text_font(label, LV_PART_MAIN), 0, 0, LV_COORD_MAX,
                    LV_TEXT_FLAG_NONE);
    return size.x;
}

lv_obj_t *hitBox(lv_obj_t *parent) {
    lv_obj_t *hit = lv_obj_create(parent);
    lv_obj_remove_style_all(hit);
    lv_obj_clear_flag(hit, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICK_FOCUSABLE);
    lv_obj_add_flag(hit, LV_OBJ_FLAG_CLICKABLE);
    return hit;
}

void mirrorPress(lv_event_t *e) {
    const lv_event_code_t code = lv_event_get_code(e);
    auto *label = static_cast<lv_obj_t *>(lv_event_get_user_data(e));
    if (code == LV_EVENT_PRESSED)
        lv_obj_add_state(label, LV_STATE_PRESSED);
    else if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST)
        lv_obj_clear_state(label, LV_STATE_PRESSED);
}

} // namespace

void TextLink::create(lv_obj_t *parent, const char *text, lv_coord_t left, lv_coord_t top, Action action,
                      const lv_style_t *style) {
    left_ = left;
    top_ = top;
    hit_ = hitBox(parent);
    label_ = theme::label(hit_, style != nullptr ? style : &theme::styles().label, text);
    lv_obj_add_style(label_, const_cast<lv_style_t *>(&theme::styles().pressed), LV_STATE_PRESSED);
    underline_ = theme::box(hit_);
    lv_obj_set_style_bg_color(underline_, theme::SCALE, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(underline_, LV_OPA_COVER, LV_PART_MAIN);
    // The word shows the pressed fill while the hit object is pressed.
    lv_obj_add_event_cb(hit_, mirrorPress, LV_EVENT_ALL, label_);
    if (action != nullptr)
        onClick(hit_, action);
    layout();
}

void TextLink::layout() {
    const lv_coord_t w = textWidth(label_);
    const lv_coord_t lineH = lv_font_get_line_height(lv_obj_get_style_text_font(label_, LV_PART_MAIN));
    const lv_coord_t hitW = LV_MAX(HIT_W, w + 16);
    const lv_coord_t hitH = LV_MAX(HIT_H, lineH + 16);
    lv_obj_set_size(hit_, hitW, hitH);
    lv_obj_set_pos(hit_, left_ - (hitW - w) / 2, top_ - (hitH - lineH) / 2);
    lv_obj_set_pos(label_, (hitW - w) / 2, (hitH - lineH) / 2);
    lv_obj_set_size(underline_, w, 2);
    lv_obj_set_pos(underline_, (hitW - w) / 2, (hitH - lineH) / 2 + lineH - 2 + UNDERLINE_OFFSET);
}

void TextLink::setText(const char *text) {
    const char *old = lv_label_get_text(label_);
    if (old != nullptr && strcmp(old, text) == 0)
        return;
    lv_label_set_text(label_, text);
    layout();
}

void TextLink::setVisible(bool visible) { theme::setVisible(hit_, visible); }

void TextLink::setEnabled(bool enabled) {
    if (enabled)
        lv_obj_add_flag(hit_, LV_OBJ_FLAG_CLICKABLE);
    else
        lv_obj_clear_flag(hit_, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_text_color(label_, enabled ? theme::ROAST : theme::GRAD, LV_PART_MAIN);
}

lv_coord_t TextLink::width() const { return textWidth(label_); }

void WordChoice::create(lv_obj_t *parent, const char *const *words, int count, lv_coord_t centerX, lv_coord_t top,
                        Select onSelect) {
    count_ = LV_MIN(count, MAX_WORDS);
    onSelect_ = onSelect;
    lv_coord_t widths[MAX_WORDS] = {};
    lv_coord_t total = 0;
    for (int i = 0; i < count_; i++) {
        hits_[i] = hitBox(parent);
        words_[i] = theme::label(hits_[i], &theme::styles().label, words[i]);
        widths[i] = textWidth(words_[i]);
        total += widths[i] + (i > 0 ? WORD_GAP : 0);
        lv_obj_set_user_data(hits_[i], reinterpret_cast<void *>(static_cast<intptr_t>(i)));
        lv_obj_add_event_cb(hits_[i], clickCb, LV_EVENT_CLICKED, this);
    }
    const lv_coord_t lineH = lv_font_get_line_height(theme::FONT_LABEL);
    lv_coord_t x = centerX - total / 2;
    for (int i = 0; i < count_; i++) {
        const lv_coord_t hitW = widths[i] + WORD_GAP;
        const lv_coord_t hitH = LV_MAX(HIT_H, lineH + 24);
        // The hit area starts just above the text and grows downwards over the index, so it stays clear of
        // controls right above the words (the target row's - / + on Brew adjust end 8 px above the words).
        lv_obj_set_size(hits_[i], hitW, hitH);
        lv_obj_set_pos(hits_[i], x - WORD_GAP / 2, top - WORD_HIT_ABOVE);
        lv_obj_set_pos(words_[i], WORD_GAP / 2, WORD_HIT_ABOVE);
        wordCenter_[i] = x + widths[i] / 2;
        x += widths[i] + WORD_GAP;
    }
    index_ = theme::box(parent);
    lv_obj_set_style_bg_color(index_, theme::RUST, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(index_, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_radius(index_, 2, LV_PART_MAIN);
    lv_obj_set_size(index_, INDEX_W, 4);
    lv_obj_set_y(index_, top + lineH + 4);
    setSelected(0);
}

void WordChoice::setSelected(int index) {
    if (index == selected_ || index < 0 || index >= count_)
        return;
    selected_ = index;
    for (int i = 0; i < count_; i++)
        lv_obj_set_style_text_color(words_[i], i == index ? theme::INK : theme::ROAST, LV_PART_MAIN);
    lv_obj_set_x(index_, wordCenter_[index] - INDEX_W / 2);
}

void WordChoice::setVisible(bool visible) {
    for (int i = 0; i < count_; i++)
        theme::setVisible(hits_[i], visible);
    theme::setVisible(index_, visible);
}

void WordChoice::clickCb(lv_event_t *e) {
    auto *self = static_cast<WordChoice *>(lv_event_get_user_data(e));
    const int index = static_cast<int>(reinterpret_cast<intptr_t>(lv_obj_get_user_data(lv_event_get_target(e))));
    if (self->onSelect_ != nullptr)
        self->onSelect_(index);
}

} // namespace anita
