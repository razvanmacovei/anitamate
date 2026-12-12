// The few parts every v3 screen is built from (docs/design/v2/spec.md v3.1, prototype statusRow, topLine,
// targetLine, readyWord, riseLine, handle, sides, fnum): bare words, hairline glyphs, a soft cream 14 % highlight only
// while pressed, no outlines.
#pragma once

#include "../Actions.h"
#include "../ViewModel.h"
#include "../theme.h"
#include "../widgets/Disc.h"
#include "../widgets/Paint.h"
#include "Screen.h"
#include <cmath>
#include <cstdio>

namespace anita::parts {

using Action = void (*)();

// A transparent touch target at (x, y, w, h); while pressed it shows a cream 14 % highlight with the given radius
// (radius < 0: no highlight). The hit area can be larger than the highlight (extHit px on every side).
lv_obj_t *hit(lv_obj_t *parent, lv_coord_t x, lv_coord_t y, lv_coord_t w, lv_coord_t h, Action action,
              lv_coord_t radius = LV_RADIUS_CIRCLE, lv_coord_t extHit = 0);
// Re-binds a touch target to another action.
void setAction(lv_obj_t *hitObj, Action action);

// A small filled dot (the Ready and verdict dots), diameter d.
lv_obj_t *dot(lv_obj_t *parent, lv_coord_t d, lv_color_t color);

// A row of words, glyphs and dots centred on one baseline. Items keep their order; hidden items take no room.
class Row {
  public:
    lv_obj_t *text(lv_obj_t *parent, const lv_font_t *font, lv_color_t color, float gapBefore = 0);
    // Glyph of the given size, w px wide in the row, centred dy px above the baseline.
    lv_obj_t *icon(lv_obj_t *parent, Icon icon, lv_coord_t size, lv_color_t color, float w, float dy, float gapBefore = 0,
                   float stroke = 1.7f);
    lv_obj_t *dotItem(lv_obj_t *parent, lv_coord_t d, lv_color_t color, float dy, float gapBefore = 0);
    void layout(lv_coord_t cx, lv_coord_t baseline);
    // Width of the visible items with their gaps.
    float width() const;
    void setVisible(bool visible);

  private:
    enum Kind : uint8_t { TEXT, ICON, DOT };
    lv_obj_t *obj_[6] = {};
    Kind kind_[6] = {};
    float w_[6] = {}, gap_[6] = {}, dy_[6] = {};
    int n_ = 0;
};

// The status row at y 42: only what needs attention. Wi-Fi or the scale when down (struck, honey), searching (pulse) or
// in setup, and update when one waits; nothing when all is well. On the machine-off screens (inPlace) the icons only
// reconnect or search. Round 13: with the live temperature on top (TempTop), around is the width of its centred text
// and the icons take its sides, first left, then right, outwards (prototype statusRow around).
class StatusRow {
  public:
    void create(lv_obj_t *parent, bool inPlace);
    void update(const ViewModel &vm, float around = 0);
    void tick(const ViewModel &vm, uint32_t nowMs);
    void setOpa(float k);

  private:
    struct Item {
        lv_obj_t *hit, *glyph, *slash;
        int state; // 0 on, 1 search, 2 off, 3 setup/new
    };
    void style(Item &it, Icon icon, int state, float pulse);
    Item items_[3] = {};
    bool inPlace_ = false;
    float k_ = 1;
};

// The top line at y 80: a transient message, else the first warning (honey, tap for the next), else the last shot
// (only where asked).
class TopLine {
  public:
    void create(lv_obj_t *parent, lv_coord_t baseline = theme::TOP_Y);
    // flush: show "Flush first" (Brew, Menu); Steam and Water have nothing to flush for
    void update(const ViewModel &vm, bool lastShot, bool warnings = true, bool flush = true);
    bool showing() const { return showing_; }

  private:
    Row msg_, warn_, last_;
    lv_obj_t *msgL_ = nullptr, *warnL_ = nullptr, *lastL_ = nullptr, *lastDot_ = nullptr, *warnHit_ = nullptr;
    lv_coord_t y_ = theme::TOP_Y;
    bool showing_ = false;
};

// "↑ 93°" / "↓ 93°": where the boiler is going.
class TargetLine {
  public:
    void create(lv_obj_t *parent, lv_coord_t baseline = theme::LINE_Y);
    void update(float target, bool up);
    void setVisible(bool v) { row_.setVisible(v); }
    void setOpa(lv_opa_t o);

  private:
    Row row_;
    lv_obj_t *arrow_ = nullptr, *label_ = nullptr;
    lv_coord_t y_ = theme::LINE_Y;
};

// "• Ready" (sage dot), or "• Steam ready" away from Brew.
class ReadyWord {
  public:
    void create(lv_obj_t *parent, const lv_font_t *font, lv_coord_t baseline);
    void update(const char *text);
    void setVisible(bool v) { row_.setVisible(v); }
    void setOpa(lv_opa_t o);
    float width() const { return row_.width(); }

  private:
    Row row_;
    lv_obj_t *dot_ = nullptr, *label_ = nullptr;
    lv_coord_t y_ = 0;
};

// "87° ↑ 93°": the live boiler and where it is going.
class RiseLine {
  public:
    void create(lv_obj_t *parent, const lv_font_t *font, lv_coord_t baseline);
    void update(float now, float target, bool up);
    void setVisible(bool v) { row_.setVisible(v); }
    float width() const { return row_.width(); }

  private:
    Row row_;
    lv_obj_t *a_ = nullptr, *arrow_ = nullptr, *b_ = nullptr;
    lv_coord_t y_ = 0;
    int size_ = 18;
};

// Round 13: the live boiler at the very top (baseline 48, the status row's height + 6, Nunito 18), on the menu, Brew,
// flush and the shot (prototype tempTop). Full (menu, flush): "58° ↑ 93°" while it travels, "• 92°" (sage dot, the live
// value) in the ready band. Live (Brew, the target is under the graph): "65° ↑" (honey arrow), "• 92°" when ready.
// Shot: "87°" in cream while it runs; after it "87° ↑ 93°" while the boiler climbs back, else "93°". Heater off: "31°"
// in latte. update() also places the status row's icons at the sides of the text.
class TempTop {
  public:
    enum class Kind : uint8_t { Full, Live, Shot };
    void create(lv_obj_t *parent, Kind kind);
    // Returns the width of the centred text (for StatusRow::update).
    float update(const ViewModel &vm);
    void setVisible(bool v);

  private:
    Kind kind_ = Kind::Full;
    RiseLine rise_;
    ReadyWord ready_;
    Row live_;
    lv_obj_t *liveL_ = nullptr, *liveArrow_ = nullptr;
};

// The big Fraunces numeral at y 272, digits centred with a hanging degree ring, or the group centred with a small
// unit on the baseline (a unit with a descender is lifted by 0.24 of its size).
class Hero {
  public:
    enum class Suffix : uint8_t { None, Degree, Unit };
    void create(lv_obj_t *parent, const lv_font_t *font = theme::FONT_HERO, lv_coord_t baseline = theme::HERO_Y);
    void set(const char *text, Suffix suffix, const char *unit = "", lv_color_t color = theme::CREAM);
    void setOpa(float k);
    void setVisible(bool v);
    void place(lv_coord_t cx, lv_coord_t baseline);

  private:
    void layout();
    lv_obj_t *digits_ = nullptr, *unit_ = nullptr, *ring_ = nullptr;
    const lv_font_t *font_ = theme::FONT_HERO;
    lv_coord_t cx_ = theme::CENTER, y_ = theme::HERO_Y;
    Suffix suffix_ = Suffix::None;
    float opa_ = 1;
};

// Steam and Water (spec v3.9): the live boiler at 55 % with "↑ 135°" while it travels; from the ready moment the
// target in full cream with "• Ready".
class BoilerHero {
  public:
    void create(lv_obj_t *parent);
    void update(const ViewModel &vm);
    void setVisible(bool v);

  private:
    Hero hero_;
    TargetLine target_;
    ReadyWord ready_;
};

// The back handle: a 28 x 2 px cream 45 % hairline at y 454. Round 13: only a sign, not a button (Start and the
// handle sat too close); back is a swipe up or down anywhere, which every screen with a handle takes in onSwipe.
lv_obj_t *handle(lv_obj_t *parent);

// Bare side glyphs at x 54 and 426, y 228 (‹ › on Brew, − + on Adjust, Steam, Water, Grind).
struct Sides {
    lv_obj_t *left = nullptr, *right = nullptr, *leftHit = nullptr, *rightHit = nullptr;
    void create(lv_obj_t *parent, Icon l, Icon r, Action al, Action ar, float opa = 1);
    void setVisible(bool v);
};

// Formats a temperature as whole degrees.
inline const char *deg(char *buf, size_t len, float t) {
    snprintf(buf, len, "%d", static_cast<int>(lroundf(t)));
    return buf;
}
// Fade-in fraction for an age in ms over dur ms (ease-out cubic).
inline float appear(uint32_t ageMs, uint32_t durMs) {
    const float x = ageMs >= durMs ? 1.0f : static_cast<float>(ageMs) / durMs;
    return 1 - (1 - x) * (1 - x) * (1 - x);
}

} // namespace anita::parts
