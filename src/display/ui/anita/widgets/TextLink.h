// Text link (spec 4.3 "Tare"): label text, 1.5 px scale underline 4 px under the text, inside a transparent
// hit object of at least 88 x 60 px. Pressed: the press fill shows behind the word.
#pragma once

#include "ActionCircle.h"
#include <lvgl.h>

namespace anita {

class TextLink {
  public:
    // left: x of the text's left edge; top: text box top (parent coordinates).
    void create(lv_obj_t *parent, const char *text, lv_coord_t left, lv_coord_t top, Action action = nullptr,
                const lv_style_t *style = nullptr);
    void setText(const char *text);
    void setVisible(bool visible);
    void setEnabled(bool enabled);
    lv_coord_t width() const; // text width
    lv_obj_t *obj() const { return hit_; }
    lv_obj_t *label() const { return label_; }

  private:
    void layout();

    lv_obj_t *hit_ = nullptr;
    lv_obj_t *label_ = nullptr;
    lv_obj_t *underline_ = nullptr;
    lv_coord_t left_ = 0;
    lv_coord_t top_ = 0;
};

// Two or more words as a choice (spec 4.4 "Stop by weight / by time", 4.11 mode): the selected word is ink
// with an 18 px rust index 4 px below, the others roast; 40 px between words. Each word is a hit area.
class WordChoice {
  public:
    using Select = void (*)(int index);
    static constexpr int MAX_WORDS = 4;

    // Words centred as a row on centerX with text top at top.
    void create(lv_obj_t *parent, const char *const *words, int count, lv_coord_t centerX, lv_coord_t top, Select onSelect);
    void setSelected(int index);
    void setVisible(bool visible);
    int selected() const { return selected_; }

  private:
    static void clickCb(lv_event_t *e);

    lv_obj_t *words_[MAX_WORDS] = {};
    lv_obj_t *hits_[MAX_WORDS] = {};
    lv_obj_t *index_ = nullptr;
    lv_coord_t wordCenter_[MAX_WORDS] = {};
    int count_ = 0;
    int selected_ = -1;
    Select onSelect_ = nullptr;
};

} // namespace anita
