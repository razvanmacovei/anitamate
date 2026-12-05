// Brew progress ruler (spec 2.3 / 4.6): 2 px grad track from x1 to x2, lit part 4 px ink up to the progress,
// ticks at 25/50/75 % (2 px scale, 6 px below), a 3 px rust target end 20 px tall at x2 and an optional
// 2 px ink phase mark 6 px above the line. One object, one draw callback, invalidated only when a pixel moves.
#pragma once

#include <lvgl.h>

namespace anita {

class Ruler {
  public:
    // y is the line centre (parent coordinates).
    void create(lv_obj_t *parent, lv_coord_t x1, lv_coord_t x2, lv_coord_t y);
    void setProgress(float fraction);  // 0..1, clamped
    void setPhaseMark(float fraction); // < 0 hides it
    void setTicks(bool visible);       // the 25/50/75 % ticks
    void setTargetEnd(bool visible);   // the rust target end
    void setVisible(bool visible);
    lv_obj_t *obj() const { return obj_; }

  private:
    static void drawCb(lv_event_t *e);
    lv_coord_t litX(float fraction) const;

    lv_obj_t *obj_ = nullptr;
    lv_coord_t x1_ = 0;
    lv_coord_t x2_ = 0;
    lv_coord_t litPx_ = -1;
    lv_coord_t markPx_ = -1;
    bool ticks_ = true;
    bool targetEnd_ = true;
};

} // namespace anita
