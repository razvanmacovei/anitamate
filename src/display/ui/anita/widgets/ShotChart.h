// Recorder trace of the running shot (spec 4.8): no box, no grid; 2 px grad baseline, x ticks every 10 s,
// y ticks at 3/6/9/12 bar on the left. Pressure (roast, 0..12 bar), flow (scale, 0..4 g/s) and weight (ink,
// 0..target + 10 %) from a ShotRecorder. Temperature is not plotted (the left arc shows it). The x span is
// max(profile time, 36 s) and grows when the shot runs longer. Decimated to one point per 2 px.
#pragma once

#include "../ShotRecorder.h"
#include <lvgl.h>

namespace anita {

class ShotChart {
  public:
    // Plot area in parent coordinates (spec: x 104..376, y 190..298).
    void create(lv_obj_t *parent, lv_coord_t x1, lv_coord_t y1, lv_coord_t x2, lv_coord_t y2);
    void setRecorder(const ShotRecorder *recorder);
    void setWeightVisible(bool visible);
    // Takes the recorder's new samples. While the time span and the weight scale stay the same only the strip
    // from the previous last point to the new one is redrawn; otherwise the whole chart. Call from update().
    void refresh();
    lv_obj_t *obj() const { return obj_; }

  private:
    static void drawCb(lv_event_t *e);
    void draw(lv_draw_ctx_t *ctx);
    float spanFor(int count) const;

    lv_obj_t *obj_ = nullptr;
    const ShotRecorder *recorder_ = nullptr;
    uint32_t drawnGeneration_ = UINT32_MAX;
    bool weight_ = true;
    // What the drawing shows (set by refresh(), read by draw()), so a redraw caused by anything else paints exactly
    // what was invalidated.
    int count_ = 0;
    float span_ = 0.0f;
    float weightMax_ = 0.0f;
    float weightPeak_ = 0.0f; // highest weight sample so far
};

} // namespace anita
