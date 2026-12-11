// The v3 ground and Bloom (docs/design/v2/spec.md v3.3, v3.5): one full-screen object at the bottom of the persistent
// screen that paints the copper ground (pre-dithered radial gradient) and the flower of 7 translucent cream petals
// plus the half-open heart rosette, fill only. One state for the whole day: openness p (0 bud, reach 64 px; 1 reach
// 212 px, inside the side arcs), turn, breath, swell, strength, per-petal fill, the scrim set (quiet hollow behind
// the hero, or the shot's scrims behind the pair and the phase word) and a dim layer (always-on clock, resting).
//
// Renderer (from the measured bench renderer, BloomField): every element is a flat-alpha cream circle, so a pixel's
// colour depends only on how many petals and heart circles cover it. Per row the circle crossings are sorted and
// coverage is a running sum looked up in tables indexed by the baked ground map.
//
// Two ways to get pixels on the panel:
//  - LVGL path (always): LV_EVENT_DRAW_MAIN repaints whatever LVGL asks for (screen changes, text changes).
//  - Delta path (setFrameBuffer: LVGL in direct mode on the panel's own frame buffer): update() writes only the
//    pixels whose coverage changed since the last frame straight into the frame buffer, and invalidates instead
//    where those pixels fall under a protected area (text and controls above the field), so LVGL redraws the field
//    and the widget there together. This is what makes 20 fps affordable on the ESP32-S3.
// A change of strength, fill, scrims or dim repaints the whole field through LVGL (these only change with a screen).
#pragma once

#include <lvgl.h>
#include <stdint.h>

namespace anita {

class Bloom {
  public:
    struct Params {
        float p = 0.36f;    // openness 0..1
        float rot = 0;      // turn, radians
        float breath = 0;   // 0..1, already evaluated (0 = still); reach grows by 6 % at 1
        float swell = 1;    // size multiplier (the ready swell)
        float alpha = 0;    // strength 0 (no flower, ground only) or 1
        float fill = 0.06f; // per-petal fill alpha: 0.06 quiet, 0.10 brewing
        bool shotScrims = false; // scrims behind the pair and phase word instead of the hollow behind the hero
        float dim = 0;      // black layer over ground and flower (0.82 always-on clock, 0.35 resting)
        bool heart = true;  // the heart rosette
    };
    struct Stats {
        uint32_t deltaPx = 0;     // pixels written by the last update()
        uint16_t invalidated = 0; // areas handed to LVGL by the last update()
        bool full = false;        // the last update() repainted everything through LVGL
        uint32_t us = 0;          // time spent in the last update()
    };

    lv_obj_t *create(lv_obj_t *parent);
    lv_obj_t *obj() const { return obj_; }

    // The panel frame buffer (480 x 480 RGB565) that LVGL renders into in direct mode, or nullptr (LVGL path only).
    // rotated: the panel shows the picture turned 180 degrees, so a delta row lands reversed at the mirrored row.
    void setFrameBuffer(uint16_t *fb, bool rotated = false) {
        fb_ = fb;
        fbRotated_ = rotated;
        primed_ = false;
    }

    // Areas drawn by widgets above the field (screen coordinates), replaced on every call. Delta writes never touch
    // them; changed pixels inside are invalidated instead. Up to 64 areas.
    void setProtected(const lv_area_t *areas, int count);

    // Widgets the delta path composites itself (a premultiplied copy, recaptured when sig changes) instead of
    // invalidating them for LVGL: the big numerals, the words and the disc. Replaced on every call; up to 16.
    struct SpriteRef {
        lv_obj_t *obj;
        uint32_t sig; // changes whenever what the widget draws changes
    };
    void setSprites(const SpriteRef *refs, int count);

    // Applies a new state. Cheap when nothing moved.
    void update(const Params &params);
    // Repaints everything through LVGL at the next refresh (screen changes).
    void invalidateAll();

    const Stats &stats() const { return stats_; }
    // True when the flower is drawn (strength > 0).
    bool visible() const { return params_.alpha > 0.003f; }

  private:
    static void eventCb(lv_event_t *e);
    void draw(lv_draw_ctx_t *ctx);
    void deltaPass(bool heartAll);
    void primeCache();
    struct Sprite {
        lv_obj_t *obj;
        uint32_t sig;
        lv_area_t area; // screen coordinates, x2 < x1 when empty
        uint16_t *px;   // premultiplied RGB565
        uint8_t *a;     // coverage 0..32
        uint32_t cap;
    };
    bool capture(Sprite &s);
    void composite(int y, int x0, int x1, uint16_t *dst) const;
    Sprite spr_[16] = {};
    uint8_t sprCount_ = 0;

    lv_obj_t *obj_ = nullptr;
    uint16_t *fb_ = nullptr;
    bool fbRotated_ = false;
    Params params_;
    Stats stats_;
    bool primed_ = false;
    lv_area_t box_ = {0, 0, -1, -1};
    lv_area_t prot_[64];
    lv_area_t protDirty_[64];
    uint8_t protCount_ = 0;
};

} // namespace anita
