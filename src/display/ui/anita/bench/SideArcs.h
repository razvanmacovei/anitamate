// The two side scales of the "Manometer" (spec section 3): boiler temperature on the left, pump pressure on the
// right, rising from the bottom like mercury. Custom draw (no lv_arc / lv_meter), one lv_obj per side sized to
// the arc's bounding box, on lv_layer_top() so the arcs persist across screen changes and never redraw on a
// screen load. Values are smoothed (tau 80 ms) and only invalidate the changed sector.
#pragma once

#include <cmath>
#include <lvgl.h>

namespace anita {

class SideScale {
  public:
    enum class Side : uint8_t { Left, Right };
    // Ok: graduations, track, value, setpoint index. Idle: graduations and track. Error: graduations and
    // 7 rust dashes (failed sensor).
    enum class Mode : uint8_t { Ok, Idle, Error };

    void create(lv_obj_t *parent, Side side, float maxValue);

    // Mode the screen asks for. A forced mode (system states: controller offline, failed sensor) wins over it;
    // only a change of the mode actually drawn redraws the scale.
    void setMode(Mode mode);
    void setForcedMode(Mode mode);
    void clearForcedMode();
    Mode mode() const { return mode_; }
    // Live value (degC or bar). <= 0 or NAN draws no value arc. Smoothed by tick().
    void setValue(float value);
    // Setpoint index; NAN or < 0 hides it. animate = 200 ms ease-out (user changed a target), else jump.
    void setSetpoint(float value, bool animate = false);
    void setVisible(bool visible);

    // Advances the smoothing by dtMs and invalidates what moved. Call at about 10 Hz.
    void tick(uint32_t dtMs);
    // Jumps the drawn value to the target (screenshots, screen entry).
    void snap();

    lv_obj_t *obj() const { return obj_; }

  private:
    float angleFor(float value) const;
    void invalidateSector(float a1, float a2, float rIn, float rOut);
    void invalidateAll();
    void applyMode();
    static void drawCb(lv_event_t *e);
    static void setpointAnimCb(void *var, int32_t value);
    void draw(lv_draw_ctx_t *ctx);

    lv_obj_t *obj_ = nullptr;
    Side side_ = Side::Left;
    float max_ = 1.0f;
    Mode mode_ = Mode::Idle;      // drawn (effective) mode
    Mode requested_ = Mode::Idle; // set by the screen
    Mode forcedMode_ = Mode::Idle;
    bool forced_ = false;
    float target_ = 0.0f;      // value requested
    float smoothed_ = 0.0f;    // exponential smoothing state
    float drawnValue_ = 0.0f;  // value the drawn arc represents
    float setpoint_ = NAN;     // requested setpoint value
    float setpointAngle_ = NAN; // drawn index angle (animated)
};

// Both scales. Temperature 0..160 degC on the left, pressure 0..12 bar on the right.
class SideArcs {
  public:
    static constexpr float TEMP_MAX = 160.0f;
    static constexpr float PRESSURE_MAX = 12.0f;

    void create(lv_obj_t *parent = lv_layer_top());
    void tick(uint32_t dtMs);
    void snap();
    void setVisible(bool visible);

    SideScale temperature;
    SideScale pressure;
};

} // namespace anita
