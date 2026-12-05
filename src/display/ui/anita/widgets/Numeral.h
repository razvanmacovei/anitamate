// Big Fraunces numerals with a small Nunito unit (spec 2.2): the value and its unit are separate labels on a
// shared baseline with a gap of 0.14 em of the unit font (as the mockups' CSS), centred as a group. Digits sit in fixed cells, so the group only changes
// width when the number of characters changes. Text is only touched when it changes.
#pragma once

#include <lvgl.h>

namespace anita {

// Space between a numeral and its unit: 0.14 em of the unit's font (4 px for the 32 px unit, 3 px at 18 px).
lv_coord_t unitGap(const lv_font_t *unitFont);

class Numeral {
  public:
    // valueStyle: theme styles hero / pair / title / figure; unitStyle: unit (for hero and pair) or label.
    // The group is centred on centerX with the value's text box top at top (parent coordinates).
    void create(lv_obj_t *parent, const lv_style_t *valueStyle, const lv_style_t *unitStyle, lv_coord_t centerX,
                lv_coord_t top);

    // unit may be null or "" for no unit.
    void set(const char *value, const char *unit);
    void setPos(lv_coord_t centerX, lv_coord_t top);
    void setVisible(bool visible);
    void setColor(lv_color_t valueColor);

    lv_coord_t width() const { return width_; }
    lv_coord_t height() const;
    lv_obj_t *obj() const { return box_; }
    lv_obj_t *valueLabel() const { return value_; }
    lv_obj_t *unitLabel() const { return unit_; }

  private:
    void layout();

    lv_obj_t *box_ = nullptr;
    lv_obj_t *value_ = nullptr;
    lv_obj_t *unit_ = nullptr;
    lv_coord_t centerX_ = 240;
    lv_coord_t top_ = 0;
    lv_coord_t width_ = 0;
};

// Live pair "32 s | 36 g" (spec 4.6): two pair-size numerals with a 2 px scale separator 0.6 em tall and
// 0.32 em of space on each side, centred as a whole. With the right side hidden the left numeral is centred alone.
class Pair {
  public:
    void create(lv_obj_t *parent, lv_coord_t top, const lv_style_t *valueStyle = nullptr);
    void set(const char *leftValue, const char *leftUnit, const char *rightValue, const char *rightUnit);
    void setRightVisible(bool visible);
    void setVisible(bool visible);
    lv_coord_t width() const; // whole pair width, to drop the unit above 340 px

    Numeral left;
    Numeral right;

  private:
    void layout();

    lv_obj_t *separator_ = nullptr;
    lv_coord_t top_ = 0;
    lv_coord_t gap_ = 29;
    bool rightVisible_ = true;
};

} // namespace anita
