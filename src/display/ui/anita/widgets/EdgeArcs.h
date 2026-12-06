// The two thin, unlabelled edge arcs of v3 (docs/design/v2/spec.md v3.1, v3.10): r 228, 2 px, no track.
// Left, 130 deg (bottom) to 230 deg (top): the boiler, filled from the bottom to the live temperature, honey while it
// travels and cream at the target, with an 18 px setpoint tick (r 219 to 237, 1.5 px cream 85 %) drawn over the
// fill. The scale is fixed per mode (20 to 140 degC, 20 to 170 in Steam and the hot error) and eased on a change.
// Right (round 9), 50 deg (bottom) to -50 deg: the cup weight during a shot and on Done, on a fixed scale of 0 to
// 1.25 x the target yield, honey below the target, cream at it, dashed when estimated (no scale), with the same tick
// at the target. Pressure is not on the rim.
// Two small objects on the persistent screen; only what changed is invalidated.
#pragma once

#include <cmath>
#include <lvgl.h>

namespace anita {

class EdgeArcs {
  public:
    struct State {
        bool left = false;      // the boiler arc is shown (machine on, turning off, hot and sensor errors)
        float temp = 0;         // degC
        float hi = 140;         // top of the scale (eased by the caller)
        float setpoint = NAN;   // tick, NAN for none
        float melt = 1;         // 0 honey (travelling) .. 1 cream (at target)
        bool fault = false;     // sensor fault: honey dashes
        bool right = false;     // the weight arc is shown (brewing, Done)
        float grams = 0;
        float yield = 36;       // target, the tick
        bool estimated = false; // no scale: dashed
        float opa = 1;          // both arcs (0.5 while resting)
    };

    void create(lv_obj_t *parent);
    void update(const State &s);
    lv_obj_t *leftObj() const { return left_; }
    lv_obj_t *rightObj() const { return right_; }

    static constexpr float R = 228, A0 = 130, SPAN = 100, TMIN = 20, WMAX = 1.25f;
    static float angleFor(float temp, float hi);

  private:
    static void drawCb(lv_event_t *e);
    lv_obj_t *left_ = nullptr;
    lv_obj_t *right_ = nullptr;
    State s_;
    // what is drawn, quantised
    int leftKey_[6] = {-1, -1, -1, -1, -1, -1};
    int rightKey_[4] = {-1, -1, -1, -1};
};

} // namespace anita
