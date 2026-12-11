#include "ErrorPopup.h"

#include "../theme.h"
#include "Paint.h"
#include <cstring>

namespace anita {

using namespace theme;

namespace {
constexpr lv_coord_t D = 380, CLOSE_Y = 352;
template <size_t N> void copy(char (&dst)[N], const char *src) {
    strncpy(dst, src ? src : "", N - 1);
    dst[N - 1] = '\0';
}
} // namespace

void ErrorPopup::create(lv_obj_t *parent) {
    backdrop_ = box(parent);
    setPos(backdrop_, 0, 0);
    setSize(backdrop_, 480, 480);
    lv_obj_set_style_bg_color(backdrop_, lv_color_black(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(backdrop_, opa(0.55f), LV_PART_MAIN);
    lv_obj_add_flag(backdrop_, LV_OBJ_FLAG_CLICKABLE); // swallows touches meant for the screen below

    lv_obj_t *sheet = box(backdrop_);
    setPos(sheet, CENTER - D / 2, CENTER - D / 2);
    setSize(sheet, D, D);
    lv_obj_set_style_radius(sheet, LV_RADIUS_CIRCLE, LV_PART_MAIN);
    lv_obj_set_style_bg_color(sheet, DEEP, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(sheet, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_color(sheet, CREAM, LV_PART_MAIN);
    lv_obj_set_style_border_opa(sheet, opa(0.18f), LV_PART_MAIN);
    lv_obj_set_style_border_width(sheet, 1, LV_PART_MAIN);

    lv_obj_t *alert = iconObj(backdrop_, Icon::Alert, 34, HONEY, 1.7f);
    placeIcon(alert, CENTER, 148);

    title_ = label(backdrop_, FONT_N22, CREAM, "", 300);
    message_ = lv_label_create(backdrop_);
    lv_obj_remove_style_all(message_);
    lv_obj_set_style_text_font(message_, FONT_N18, LV_PART_MAIN);
    lv_obj_set_style_text_color(message_, LATTE, LV_PART_MAIN);
    lv_obj_set_style_text_align(message_, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_set_style_text_line_space(message_, 4, LV_PART_MAIN);
    lv_label_set_long_mode(message_, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(message_, 290);
    lv_obj_set_pos(message_, CENTER - 145, 232);

    lv_obj_t *ring = box(backdrop_);
    setPos(ring, CENTER - 26, CLOSE_Y - 26);
    setSize(ring, 52, 52);
    lv_obj_set_style_radius(ring, LV_RADIUS_CIRCLE, LV_PART_MAIN);
    lv_obj_set_style_border_color(ring, CREAM, LV_PART_MAIN);
    lv_obj_set_style_border_opa(ring, opa(0.4f), LV_PART_MAIN);
    lv_obj_set_style_border_width(ring, 1, LV_PART_MAIN);
    lv_obj_set_style_bg_color(ring, CREAM, LV_PART_MAIN | LV_STATE_PRESSED);
    lv_obj_set_style_bg_opa(ring, opa(0.14f), LV_PART_MAIN | LV_STATE_PRESSED);
    lv_obj_add_flag(ring, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_ext_click_area(ring, 10);
    lv_obj_add_event_cb(ring, closeCb, LV_EVENT_CLICKED, this);
    lv_obj_t *x = iconObj(backdrop_, Icon::Close, 22, CREAM, 1.7f);
    placeIcon(x, CENTER, CLOSE_Y);

    theme::setVisible(backdrop_, false);
}

bool ErrorPopup::push(const char *title, const char *message) {
    for (int i = 0; i < count_; i++)
        if (strcmp(queue_[i].title, title) == 0)
            return false;
    if (count_ == MAX) { // full: the oldest waiting one makes room, the shown one stays
        memmove(&queue_[1], &queue_[2], sizeof(Entry) * (MAX - 2));
        count_--;
    }
    copy(queue_[count_].title, title);
    copy(queue_[count_].message, message);
    if (++count_ == 1)
        show();
    return true;
}

void ErrorPopup::close() {
    if (count_ == 0)
        return;
    memmove(&queue_[0], &queue_[1], sizeof(Entry) * (MAX - 1));
    count_--;
    show();
}

void ErrorPopup::show() {
    theme::setVisible(backdrop_, count_ > 0);
    if (count_ == 0)
        return;
    setText(title_, queue_[0].title);
    placeBaseline(title_, CENTER, 212);
    lv_label_set_text(message_, queue_[0].message);
    lv_obj_move_foreground(backdrop_);
}

void ErrorPopup::closeCb(lv_event_t *e) { static_cast<ErrorPopup *>(lv_event_get_user_data(e))->close(); }

} // namespace anita
