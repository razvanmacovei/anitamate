#include "ListMenu.h"

#include "../theme.h"

namespace anita {

namespace {

constexpr lv_coord_t ROW_X1 = 120; // row hit object x 120..400
constexpr lv_coord_t ROW_X2 = 400;
constexpr lv_coord_t TICK_W = 12;
constexpr lv_coord_t WORD_X = 188;
constexpr lv_coord_t INDEX_W = 30;

lv_obj_t *bar(lv_obj_t *parent, lv_color_t color) {
    lv_obj_t *obj = theme::box(parent);
    lv_obj_set_style_bg_color(obj, color, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, LV_PART_MAIN);
    return obj;
}

} // namespace

void ListMenu::create(lv_obj_t *parent, lv_coord_t lineX, lv_coord_t firstCenterY, lv_coord_t pitch) {
    parent_ = parent;
    lineX_ = lineX;
    first_ = firstCenterY;
    pitch_ = pitch;
    line_ = bar(parent, theme::GRAD);
    index_ = bar(parent, theme::RUST);
    lv_obj_set_style_radius(index_, 2, LV_PART_MAIN);
    lv_obj_set_size(index_, INDEX_W, 4);
    lv_obj_add_flag(index_, LV_OBJ_FLAG_HIDDEN);
}

int ListMenu::addRow(const char *text, Action action) {
    if (count_ >= MAX_ROWS)
        return -1;
    Row &row = rows_[count_];
    row.hit = lv_obj_create(parent_);
    lv_obj_remove_style_all(row.hit);
    lv_obj_clear_flag(row.hit, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICK_FOCUSABLE);
    lv_obj_set_size(row.hit, ROW_X2 - ROW_X1, theme::ROW_PITCH);
    onClick(row.hit, action);
    row.tick = bar(parent_, theme::SCALE);
    lv_obj_set_size(row.tick, TICK_W, 2);
    row.word = theme::label(parent_, &theme::styles().title, text);
    lv_obj_set_style_text_color(row.word, theme::ROAST, LV_PART_MAIN);
    lv_obj_add_style(row.word, const_cast<lv_style_t *>(&theme::styles().pressed), LV_STATE_PRESSED);
    lv_obj_add_event_cb(
        row.hit,
        [](lv_event_t *e) {
            auto *word = static_cast<lv_obj_t *>(lv_event_get_user_data(e));
            const lv_event_code_t code = lv_event_get_code(e);
            if (code == LV_EVENT_PRESSED)
                lv_obj_add_state(word, LV_STATE_PRESSED);
            else if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST)
                lv_obj_clear_state(word, LV_STATE_PRESSED);
        },
        LV_EVENT_ALL, row.word);
    // The index line and index sit above the hit objects visually but must not take touches.
    lv_obj_move_foreground(line_);
    lv_obj_move_foreground(index_);
    count_++;
    layout();
    return count_ - 1;
}

void ListMenu::setRowVisible(int row, bool visible) {
    if (row < 0 || row >= count_ || rows_[row].visible == visible)
        return;
    rows_[row].visible = visible;
    theme::setVisible(rows_[row].hit, visible);
    theme::setVisible(rows_[row].tick, visible);
    theme::setVisible(rows_[row].word, visible);
    layout();
}

void ListMenu::setSelected(int row) {
    if (row == selected_)
        return;
    selected_ = row;
    for (int i = 0; i < count_; i++)
        lv_obj_set_style_text_color(rows_[i].word, i == row ? theme::INK : theme::ROAST, LV_PART_MAIN);
    layout();
}

void ListMenu::centerOn(lv_coord_t centerY) {
    first_ = centerY - (visibleCount() - 1) * pitch_ / 2;
    layout();
}

void ListMenu::setFirstCenter(lv_coord_t y) {
    first_ = y;
    layout();
}

int ListMenu::visibleCount() const {
    int n = 0;
    for (int i = 0; i < count_; i++)
        n += rows_[i].visible ? 1 : 0;
    return n;
}

void ListMenu::layout() {
    const lv_coord_t wordH = lv_font_get_line_height(theme::FONT_TITLE);
    int n = 0;
    bool indexShown = false;
    for (int i = 0; i < count_; i++) {
        Row &row = rows_[i];
        if (!row.visible)
            continue;
        const lv_coord_t cy = first_ + n * pitch_;
        lv_obj_set_pos(row.hit, ROW_X1, cy - theme::ROW_PITCH / 2);
        lv_obj_set_pos(row.tick, lineX_, cy - 1);
        lv_obj_set_pos(row.word, WORD_X, cy - wordH / 2 - 2);
        if (i == selected_) {
            lv_obj_set_pos(index_, lineX_ - 14, cy - 2);
            indexShown = true;
        }
        n++;
    }
    theme::setVisible(index_, indexShown);
    theme::setVisible(line_, n > 0);
    if (n > 0) {
        lv_obj_set_pos(line_, lineX_ - 1, first_);
        lv_obj_set_size(line_, 2, LV_MAX(2, (n - 1) * pitch_));
    }
}

} // namespace anita
