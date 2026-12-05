// Grind (spec 4.11, screen-11-grind.png).
//
// Old EEZ GrindScreen, kept function by function:
// - title "Grind"                                    -> title
// - mode switch (onVolumetricClick toggles time /    -> words "By weight" / "by time" (tap the other word =
//   weight), hidden unless volumetric_available &&      onVolumetricClick), plus the scale line; both hidden
//   bluetooth_scales; shows the live weight             under the same rule
// - mode switch long press (onVolumetricHold = tare) -> "Tare" link on the scale line
// - target weight "%.1f g" / target time, each with  -> hero "18.0 g" / "12.0 s" with secondary - / +
//   - / + (onGrindTimeLower / Raise)                    (same actions, the controller picks weight or time)
// - start button (onGrindToggle), checked while      -> primary circle, play / stop while grinding
//   ui_flags.grind_active
// - dials: menu icon (onMenuClick), swipe up         -> swipe up opens the Menu (AnitaUI gesture)
#include "ScreenKit.h"

namespace anita {

namespace {

// The digit fonts' LVGL line box puts the hero 14 px higher than the mockup's CSS box, and the title 2 px lower
// (measured against screen-11). Spec tops plus these offsets land on the mockup.
constexpr lv_coord_t HERO_DY = 14;
constexpr lv_coord_t TITLE_DY = -2;

constexpr lv_coord_t TITLE_TOP = 62 + TITLE_DY;
constexpr lv_coord_t MODE_TOP = 108;
constexpr lv_coord_t HERO_TOP = 150 + HERO_DY;
constexpr lv_coord_t STEP_Y = 206;
constexpr lv_coord_t SCALE_TOP = 278;
constexpr lv_coord_t CONTROL_Y = 384;

// Scale line geometry (mockup): 20 px glyph, 8 px to the weight, 16 px from the unit to "Tare".
constexpr lv_coord_t SCALE_ICON = 24; // glyph box; the scale glyph itself is 20 px wide
constexpr lv_coord_t SCALE_ICON_GAP = 6;
constexpr lv_coord_t SCALE_TARE_GAP = 16;

// Distance from a label's text box top to its baseline.
lv_coord_t ascent(const lv_font_t *font) { return font->line_height - font->base_line; }

// Weight and time get one decimal ("18.0 g", "12.0 s") until three digits, then none, so the hero stays clear of
// the - / + circles.
const char *fmtTarget(char *buf, size_t len, float value) { return fmtNum(buf, len, value, value >= 99.95f ? 0 : 1); }

// Scale line (spec 4.3 / 4.11): scale glyph, live weight in ink with a haze unit, "Tare" link, centred on the
// screen as one group. Moves only when the weight's number of digits changes.
class ScaleLine {
  public:
    void create(lv_obj_t *parent, lv_coord_t top) {
        const theme::Styles &s = theme::styles();
        top_ = top;
        const lv_coord_t baseline = top + ascent(theme::FONT_FIGURE);

        icon_ = glyphIcon(parent, Glyph::Scale, SCALE_ICON, theme::ROAST);
        lv_obj_set_y(icon_, baseline - SCALE_ICON / 2 - 8); // the glyph (base line at +6) stands on the baseline

        weight_.create(parent, &s.figure, &s.label, theme::CENTER, top);
        weight_.setColor(theme::INK);
        lv_obj_set_style_text_color(weight_.unitLabel(), theme::HAZE, LV_PART_MAIN);

        // "Tare" shares the weight's baseline.
        tare_.create(parent, "Tare", 0, baseline - ascent(theme::FONT_LABEL), actions::tare);
        tareLeft_ = 0;
        set(0.0f);
    }

    void set(float grams) {
        char num[12];
        weight_.set(fmtNum(num, sizeof(num), grams, 1), "g");
        if (weight_.width() != laidOutWidth_)
            layout();
    }

    void setVisible(bool visible) {
        theme::setVisible(icon_, visible);
        weight_.setVisible(visible);
        tare_.setVisible(visible);
    }

  private:
    void layout() {
        laidOutWidth_ = weight_.width();
        const lv_coord_t total = SCALE_ICON + SCALE_ICON_GAP + laidOutWidth_ + SCALE_TARE_GAP + tare_.width();
        const lv_coord_t x0 = theme::CENTER - total / 2;
        lv_obj_set_x(icon_, x0);
        const lv_coord_t weightLeft = x0 + SCALE_ICON + SCALE_ICON_GAP;
        weight_.setPos(weightLeft + laidOutWidth_ / 2, top_);
        // TextLink has no move: shift its hit object by the change of the text's left edge.
        const lv_coord_t tareLeft = weightLeft + laidOutWidth_ + SCALE_TARE_GAP;
        lv_obj_t *hit = tare_.obj();
        lv_obj_set_x(hit, lv_obj_get_style_x(hit, LV_PART_MAIN) + (tareLeft - tareLeft_));
        tareLeft_ = tareLeft;
    }

    lv_obj_t *icon_ = nullptr;
    Numeral weight_;
    TextLink tare_;
    lv_coord_t top_ = 0;
    lv_coord_t tareLeft_ = 0;
    lv_coord_t laidOutWidth_ = -1;
};

// Index 0 = "By weight", 1 = "by time". The mode is one setting (volumetric target), toggled like the old
// switch; tapping the word that is already selected does nothing.
void selectMode(int index) { actions::grindMode(index == 0); }

class GrindScreen : public Screen {
  public:
    void create(lv_obj_t *root, const ViewModel &vm) override {
        const theme::Styles &s = theme::styles();
        title = theme::label(root, &s.title, "Grind");
        theme::placeCentered(title, TITLE_TOP);

        static const char *const WORDS[] = {"By weight", "by time"};
        mode.create(root, WORDS, 2, theme::CENTER, MODE_TOP, selectMode);

        hero.create(root, &s.hero, &s.unit, theme::CENTER, HERO_TOP);
        minus.create(root, ActionCircle::Kind::Secondary, 84, STEP_Y, Glyph::Minus, nullptr, actions::grindTargetLower);
        plus.create(root, ActionCircle::Kind::Secondary, 396, STEP_Y, Glyph::Plus, nullptr, actions::grindTargetRaise);

        scale.create(root, SCALE_TOP);

        start.create(root, ActionCircle::Kind::Primary, theme::CENTER, CONTROL_Y, Glyph::Play, nullptr,
                     actions::grindToggle);
    }

    void update(const ViewModel &vm) override {
        // Old rule: the mode switch (with the live weight and the tare long press) shows only with a healthy scale.
        const bool withScale = vm.system.volumetricAvailable && vm.system.scaleAvailable;
        mode.setVisible(withScale);
        mode.setSelected(vm.ui.grindVolumetric ? 0 : 1);
        scale.setVisible(withScale);
        if (withScale)
            scale.set(vm.scale.weight);

        char num[12];
        if (vm.ui.grindVolumetric)
            hero.set(fmtTarget(num, sizeof(num), vm.grind.targetWeight), "g");
        else
            hero.set(fmtTarget(num, sizeof(num), vm.grind.targetTimeMs / 1000.0f), "s");

        start.setGlyph(vm.ui.grindActive ? Glyph::Stop : Glyph::Play);
    }

    bool swipeUpOpensMenu(const ViewModel &) const override { return true; }

  private:
    lv_obj_t *title = nullptr;
    WordChoice mode;
    Numeral hero;
    ActionCircle minus, plus, start;
    ScaleLine scale;
};

} // namespace

std::unique_ptr<Screen> makeGrindScreen() { return std::unique_ptr<Screen>(new GrindScreen()); }

} // namespace anita
