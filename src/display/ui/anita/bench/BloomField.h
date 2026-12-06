// "Bloom", the v2 brewing field (docs/design/v2): 7 translucent cream petals that open with the weight, a heart
// rosette and the faint destination rings, on the copper gradient. One full-screen lv_obj at the bottom of the
// brew screen; the overlay (side arcs, pair, phase, Stop) are ordinary widgets above it.
//
// Rendering is a scanline span renderer (every element is a flat-alpha cream circle or a thin ring, so a pixel's
// colour depends only on how many of each kind cover it): per row, crossings are sorted, coverage is an integer
// sum of per-class weights looked up in a table, and runs are filled from a colour table indexed by the baked
// ground map. See docs/design/v2 anim-bloom-lvgl.md for the maths.
//
// Two ways to get pixels on the panel:
//  - LVGL path (always): LV_EVENT_DRAW_MAIN repaints whatever LVGL asks for (screen load, overlay changes).
//  - Delta path (setFrameBuffer, LVGL in direct mode on the panel's own frame buffer): update() writes only the
//    pixels whose coverage changed since the last frame straight into the frame buffer (a 1 px growth step
//    touches about 10 % of the disc), and asks LVGL to redraw only where those pixels fall under an overlay
//    widget (protect()). This is what makes 25 fps affordable on the ESP32-S3 (PSRAM writes are ~30 MB/s).
//
// Bench only for now (env:display-anim-bench defines ANITA_ANIM_BENCH); drop the guard to integrate.
#pragma once
#ifdef ANITA_ANIM_BENCH

#include <lvgl.h>
#include <stdint.h>

namespace anita {

class BloomField {
  public:
    struct State {
        float t = 0;        // seconds since the shot started (keeps running after the stop)
        float grams = 0;    // scale reading as received (0.1 g steps at about 10 Hz); smoothed here
        float target = 36;  // target yield
        float tStop = -1;   // stop time, < 0 while brewing
        float windowStart = 25, windowEnd = 32;
        bool reduced = false; // reduced motion: no turn, no breathing
    };
    struct Options {
        bool rotate = true;    // 1.2 deg/s turn (delta cost: every edge moves a little each frame)
        bool heart = true;     // heart rosette
        bool windowArc = true; // time window arc at 12 o'clock (drawn by LVGL, protected in delta mode)
        float smoothTau = 0.18f; // s, critically damped follow of the 10 Hz grams so every frame moves a little
        float rim = 240;         // radius the open bloom reaches at the target (240: the panel edge)
    };
    struct Stats {
        uint32_t deltaPx = 0;   // pixels written by the last update()
        uint32_t deltaRows = 0; // rows that had at least one changed pixel
        uint16_t invalidated = 0; // overlay areas handed to LVGL by the last update()
        bool full = false;        // last update() repainted every row (first frame)
        uint32_t us = 0;          // time spent in the last update()
    };

    lv_obj_t *create(lv_obj_t *parent, const Options &options);
    lv_obj_t *create(lv_obj_t *parent) { return create(parent, Options()); }
    void destroy();

    // The panel frame buffer (480 x 480 RGB565) that LVGL renders into in direct mode. nullptr: LVGL path only
    // (update() invalidates the bloom's bounding box instead).
    void setFrameBuffer(uint16_t *fb) {
        fb_ = fb;
        primed_ = false; // the next update() repaints every row and rebuilds the crossing cache
    }

    // An area drawn by a widget above the field (screen coordinates). Delta writes never touch it; changed pixels
    // inside it are invalidated instead, so LVGL redraws the field and the widget there together. Up to 64 areas.
    void protect(const lv_area_t &area);
    // Protects a thin ring segment centred on (cx, cy) as a stack of small row bands (angles in degrees, LVGL
    // convention: 0 at 3 o'clock, clockwise), so only pixels near the arc itself go to LVGL.
    void protectRing(float cx, float cy, float rIn, float rOut, float a0, float a1, int bandRows = 12);
    void clearProtected() { protCount_ = 0; }

    // A widget the field draws itself: a premultiplied off-screen copy is composited into every pixel the field
    // writes, so the field never needs LVGL to repaint text on top of it. The widget must live in a hidden
    // container (LVGL then neither draws nor invalidates it; lv_obj_redraw still renders it for the copy). Call
    // overlayChanged() after its text, style or position changed. Up to 16 widgets.
    bool addOverlay(lv_obj_t *obj);
    void overlayChanged(lv_obj_t *obj);
    void clearOverlays();

    // Call once per display frame (20 to 30 fps). dt in seconds since the previous call.
    void update(const State &s, float dt);
    const Stats &stats() const { return stats_; }

    lv_obj_t *obj() const { return obj_; }

    // Bench: CPU cycles per stage since the last call (0 crossings, 1 changed intervals, 2 protected cut, 3 sort,
    // 4 delta fill, 5 write-back + invalidate, 6 LVGL path crossings + sort, 7 LVGL path fill).
    static constexpr int PROF_SLOTS = 8;
    static void takeProfile(uint32_t out[PROF_SLOTS]);
    // Bench: re-renders every row from scratch and counts frame-buffer pixels that differ (outside protected
    // areas, which LVGL draws over). First mismatch in worstX/worstY.
    uint32_t verify(int &worstX, int &worstY);

  private:
    static void eventCb(lv_event_t *e);
    void draw(lv_draw_ctx_t *ctx);
    void deltaPass(bool full, bool heartAll, bool ghostAll);
    struct Sprite {
        lv_obj_t *obj;
        lv_area_t area; // field coordinates, x2 < x1 when empty
        uint16_t *px;   // premultiplied RGB565
        uint8_t *a;     // coverage 0..32
        uint32_t cap;
    };
    bool renderSprite(Sprite &s, lv_area_t &changed);
    void composite(int y, int x0, int x1, uint16_t *dst) const;
    Sprite spr_[16];
    uint8_t sprCount_ = 0;
    int arcDeg_ = -1;

    lv_obj_t *obj_ = nullptr;
    uint16_t *fb_ = nullptr;
    Options opt_;
    Stats stats_;
    float shown_ = 0, shownV_ = 0; // smoothed grams and its velocity
    bool primed_ = false;
    lv_area_t box_ = {0, 0, -1, -1};
    lv_area_t prot_[64];
    lv_area_t protDirty_[64 + 8]; // + the window arc bands
    uint8_t protCount_ = 0;
};

} // namespace anita

#endif
