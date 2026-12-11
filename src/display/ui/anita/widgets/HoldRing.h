// Round 13 (prototype holdRing): hold the screen anywhere for 2 s and the machine turns off. From 300 ms a cream 3 px
// line runs round the rim at r 234 (just outside the edge arcs' r 228), clockwise from 12 o'clock; at 2 s the circle
// is closed. One full-screen, non-clickable object on the top layer; only the sector that grew is invalidated.
#pragma once

#include <lvgl.h>

namespace anita {

class HoldRing {
  public:
    static constexpr float R = 234, WIDTH = 3;

    void create(lv_obj_t *layer);
    // 0 hides the ring, 1 is the full circle.
    void set(float k);
    bool shown() const { return k_ > 0; }

  private:
    static void drawCb(lv_event_t *e);
    void invalidate(float k0, float k1);
    lv_obj_t *obj_ = nullptr;
    float k_ = 0;
};

} // namespace anita
