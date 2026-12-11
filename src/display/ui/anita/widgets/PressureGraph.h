// Round 13: the profile's pressure as a graph (prototype profileGraph, shotGraph). One widget, two uses:
//  - Brew: the selected profile's curve, honey 2.5 px over a soft honey fill, "9 bar" over its peak and the time at
//    the bottom right. Drawn at 55 % while the boiler travels (setOpa), full when ready.
//  - The shot: the same curve faint (cream 30 %, dashed) as the target, the live pressure from the ShotRecorder in
//    honey over it with a dot at its head while it runs, and the good time window as a sage bar on the baseline. The
//    time axis is the profile's time, stretched if the shot runs longer. No pressure number (owner: the graph shows it).
// No box, no grid: a cream 25 % baseline. While the shot runs only the strip that changed is redrawn.
#pragma once

#include "../ShotRecorder.h"
#include "../ViewModel.h"
#include <lvgl.h>

namespace anita {

class PressureGraph {
  public:
    enum class Mode : uint8_t { Profile, Shot };
    // Plot area in screen coordinates.
    void create(lv_obj_t *parent, lv_coord_t x1, lv_coord_t y1, lv_coord_t x2, lv_coord_t y2, Mode mode);
    // The profile curve (ProfileVM curve). Redraws only when it changed.
    void setProfile(const ProfileVM &profile);
    // Shot mode: the recorder and whether the shot still runs (the head dot). Call from update().
    void setShot(const ShotRecorder *recorder, bool running);
    void setOpa(float k);
    void setVisible(bool v);
    lv_obj_t *obj() const { return obj_; }

  private:
    static void drawCb(lv_event_t *e);
    void draw(lv_draw_ctx_t *ctx);
    float span() const;
    float pAt(float t) const;

    lv_obj_t *obj_ = nullptr;
    Mode mode_ = Mode::Profile;
    int n_ = 0;
    float t_[VM_PROFILE_CURVE_POINTS] = {}, p_[VM_PROFILE_CURVE_POINTS] = {};
    float expected_ = 30, peakP_ = 0, peakT_ = 0;
    char id_[40] = "";
    const ShotRecorder *recorder_ = nullptr;
    uint32_t drawnGen_ = UINT32_MAX;
    int count_ = 0;
    bool running_ = false;
    float span_ = 30;
    float opa_ = -1;
};

} // namespace anita
