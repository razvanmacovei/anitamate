// Menu as an index on a vertical scale (spec 4.2): a 2 px grad line at x 158 from the first to the last row
// centre, each row a 12 px scale tick and a Fraunces 34 word at x 188; the current row is ink with a 30 px rust
// index. Rows are full-width 60 px hit objects. Hidden rows close up (positions are recomputed).
#pragma once

#include "ActionCircle.h"
#include <lvgl.h>

namespace anita {

class ListMenu {
  public:
    static constexpr int MAX_ROWS = 8;

    // lineX: x of the vertical index line; firstCenterY: centre of the first visible row; pitch: row spacing.
    void create(lv_obj_t *parent, lv_coord_t lineX = 158, lv_coord_t firstCenterY = 116, lv_coord_t pitch = 60);
    int addRow(const char *text, Action action);
    void setRowVisible(int row, bool visible);
    void setSelected(int row); // -1 = none
    // Re-centres the visible rows on the screen centre band: first centre = centerY - (n - 1) * pitch / 2.
    void centerOn(lv_coord_t centerY);
    void setFirstCenter(lv_coord_t y);
    int visibleCount() const;
    lv_obj_t *rowObj(int row) const { return row >= 0 && row < count_ ? rows_[row].hit : nullptr; }

  private:
    struct Row {
        lv_obj_t *hit = nullptr;
        lv_obj_t *tick = nullptr;
        lv_obj_t *word = nullptr;
        bool visible = true;
    };
    void layout();

    lv_obj_t *parent_ = nullptr;
    lv_obj_t *line_ = nullptr;
    lv_obj_t *index_ = nullptr;
    Row rows_[MAX_ROWS];
    int count_ = 0;
    int selected_ = -1;
    lv_coord_t lineX_ = 158;
    lv_coord_t first_ = 116;
    lv_coord_t pitch_ = 60;
};

} // namespace anita
