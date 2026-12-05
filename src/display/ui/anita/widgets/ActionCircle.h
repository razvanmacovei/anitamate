// Outline circle control (spec 2.3): primary d 76 with a 2 px rust ring, secondary d 56 / small d 44 with a
// scale ring, a 2 px ink line-art glyph in the middle and an optional caption label under it. The hit area is
// always at least 88 px (ext_click_area). Pressed: press fill, in 0 ms, out 120 ms. Disabled: grad ring and glyph.
#pragma once

#include "Glyphs.h"
#include <lvgl.h>

namespace anita {

using Action = void (*)();

// Calls fn on LV_EVENT_CLICKED of obj (fn is stored in the event user data).
void onClick(lv_obj_t *obj, Action fn);

class ActionCircle {
  public:
    enum class Kind : uint8_t { Primary, Secondary, Small };

    // Creates the circle centred on (cx, cy) of parent. caption may be null; captionTop is the caption's text
    // top (default: 12 px under the circle). action may be null (set later with onClick(obj(), ...)).
    void create(lv_obj_t *parent, Kind kind, lv_coord_t cx, lv_coord_t cy, Glyph glyph, const char *caption = nullptr,
                Action action = nullptr, lv_coord_t captionTop = -1, lv_coord_t diameter = 0);

    void setGlyph(Glyph glyph);
    void setCaption(const char *caption);
    void setEnabled(bool enabled);
    void setVisible(bool visible);
    void setKind(Kind kind); // e.g. rust ring when a secondary becomes the primary choice

    lv_obj_t *obj() const { return obj_; }
    lv_obj_t *caption() const { return caption_; }
    Glyph glyph() const { return glyph_; }

  private:
    static void drawCb(lv_event_t *e);
    void applyRing();

    lv_obj_t *obj_ = nullptr;
    lv_obj_t *caption_ = nullptr;
    Kind kind_ = Kind::Primary;
    Glyph glyph_ = Glyph::None;
    bool enabled_ = true;
};

} // namespace anita
