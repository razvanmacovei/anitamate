// AnitaMate, Brewing field "Orbit" (crema swirl). LVGL 8.4, RGB565, software renderer.
// One full-screen widget that paints the copper ground and 15 translucent cream circles
// with a scanline renderer, straight into LVGL's draw buffer. Constants are shared with
// anim-orbit.js; keep them in sync.
// Bench copy of docs/design/v2 anim-orbit-lvgl/CremaField.h, only built by env:display-anim-bench.
#pragma once
#ifdef ANITA_ANIM_BENCH

#include <lvgl.h>
#include <stdint.h>

namespace anita::bench {

struct CremaInput {
    float t;           // shot time in s, frozen at the stop time
    float grams;       // weight, or the volumetric estimate when the scale is lost
    float target;      // target weight in g
    float windowStart; // s
    float windowEnd;   // s
    float flow;        // g/s
    bool pumpRunning;  // preinfusion, ramp or extraction
    bool reduced;      // "Calm screen": no orbit, the field only follows the data
};

class CremaField {
  public:
    static constexpr int W = 480;
    static constexpr int H = 480;
    static constexpr int N = 15; // 3 + 5 + 7 circles

    // ground: 480 x 480 RGB565, the same pixels as img_ground (flash or PSRAM).
    void create(lv_obj_t *parent, const uint16_t *ground);
    void start();                                     // shot start: spin 0, bud at 0 g
    void tick(const CremaInput &in, float dtSeconds); // on the 100 ms data tick
    void setVisible(bool on);
    lv_obj_t *obj() const { return obj_; }
    int active = N; // bench knob: circles drawn (8 = inner and middle rosettes only)

    // Paints `clip` (field coordinates) into `buf`, whose top-left pixel is `bufArea`'s.
    // Used by the draw event and by the benchmark.
    void renderInto(uint16_t *buf, const lv_area_t &bufArea, const lv_area_t &clip) const;

  private:
    struct Circle {
        float x, y, r, inv2r;
        int32_t a12; // alpha in 1/4096
    };
    static void eventCb(lv_event_t *e);
    void rebuildLut(float baseAlpha);
    void computeBox(lv_area_t *box) const;

    lv_obj_t *obj_ = nullptr;
    const uint16_t *ground_ = nullptr;
    Circle c_[N] = {};
    float spin_ = 0.0f;
    float lutAlpha_ = -1.0f;
    uint16_t tint_ = 0;
    lv_area_t box_ = {0, 0, -1, -1};
    bool hasBox_ = false;
    uint8_t lut_[1024] = {};  // summed light (1/256 steps) -> alpha 0..255
    uint8_t scrimX_[2][W] = {};
    uint8_t scrimY_[2][H] = {}; // already multiplied by the scrim strength
};

} // namespace anita::bench
#endif
