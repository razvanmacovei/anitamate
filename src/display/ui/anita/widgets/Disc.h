// The one disc of v3 (docs/design/v2/spec.md v3.2): centre (240, 394), drawn 72 px, touched 88 px, on every screen,
// never moving; only its glyph and fill change. Solid cream = the next step (glyph deep). Glass (cream 14 %, glyph
// cream) = a quiet option (power, Stop with an outlined square, flush) or, with the glyph at 55 %, not ready yet.
// It lives on the persistent screen above the words and eases between states (visibility tau 0.07 s, glass to solid
// 0.08 s, glyph cross-fade 0.05 s); the ready moment adds one 600 ms swell to 108 %.
#pragma once

#include "Paint.h"
#include <lvgl.h>

namespace anita {

class Disc {
  public:
    enum class Kind : uint8_t { None, Solid, Glass };
    using Action = void (*)();

    void create(lv_obj_t *parent);
    // What the current screen wants (called on every screen update).
    void set(Kind kind, Icon icon, Action action, bool dimGlyph = false);
    // Advances the easing by dt seconds; swell 1..1.08. Returns true while still moving.
    bool step(float dt, float swell);
    // Moves the disc's centre (240 by default; Done puts Again and Steam side by side at 186 and 294).
    void setCenterX(lv_coord_t cx);
    // Jumps to the wanted state (screen entry in the simulator).
    void snap();
    lv_obj_t *obj() const { return obj_; }
    bool shown() const { return k_ > 0.01f; }
    // Changes whenever the picture changes (the Bloom recaptures its copy of the disc).
    uint32_t version() const { return version_; }

  private:
    static void eventCb(lv_event_t *e);
    void draw(lv_draw_ctx_t *ctx);

    lv_obj_t *obj_ = nullptr;
    lv_coord_t cx_ = 240;
    Kind want_ = Kind::None;
    Icon wantIcon_ = Icon::None;
    bool wantDim_ = false;
    Action action_ = nullptr;
    // eased
    float k_ = 0, solid_ = 0, dim_ = 1, swell_ = 1;
    Icon icon_[2] = {Icon::None, Icon::None}; // current, previous
    float iconK_[2] = {0, 0};
    bool pressed_ = false;
    uint32_t version_ = 0;
    void changed() {
        version_++;
        lv_obj_invalidate(obj_);
    }
};

} // namespace anita
