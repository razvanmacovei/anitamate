// Status slot (spec 4 global, y 24..48): a centred row of 24 px glyphs with 16 px gaps, shown only when
// something needs attention. Warnings in roast, errors in rust. The whole row is one 88 px tall hit area.
#pragma once

#include "../ViewModel.h"
#include "ActionCircle.h"
#include "Glyphs.h"
#include <lvgl.h>

namespace anita {

class StatusSlot {
  public:
    static constexpr int MAX_ICONS = 8;

    void create(lv_obj_t *parent, Action onTap = nullptr, lv_coord_t top = 24);

    // Shows the active warnings of vm (steam switch, scale lost, scale battery, flush, water, temperature,
    // cleaning). withSystem adds the system glyphs (no Wi-Fi, update available, Bluetooth) as on Standby/Info.
    void update(const ViewModel &vm, bool withSystem = false);

    // Low level: set the glyph list directly.
    void set(const Glyph *glyphs, const lv_color_t *colors, int count);
    void setVisible(bool visible);
    lv_obj_t *obj() const { return box_; }

    // Glyph used for a warning (also for the confirm overlay rows).
    static Glyph glyphFor(Warning warning);

  private:
    lv_obj_t *box_ = nullptr;
    lv_obj_t *icons_[MAX_ICONS] = {};
    Glyph glyphs_[MAX_ICONS] = {};
    lv_color_t colors_[MAX_ICONS] = {};
    int count_ = -1;
    lv_coord_t top_ = 24;
};

} // namespace anita
