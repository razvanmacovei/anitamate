// Brew (spec 4.3 ready, 4.4 adjust, 4.5 confirm overlay; mockups screen-03/04/05).
//
// One screen with three layers, all built once in create():
//   ready    profile name + chevron (opens Profiles), hero target, "30 s at 93 °C", scale line with the live weight,
//            "Tare" and the Smart Dose glyph, Flush / Brew / Adjust controls, first-run swipe hint.
//   adjust   (vm.ui.brewAdjust) "Adjust <name>", temperature and target rows with - / +, "Stop by weight / by time",
//            Save / Accept / Save as new.
//   overlay  opaque paper layer over both: "Brew anyway?" with the active warnings (vm.ui.brewConfirmVisible,
//            Back / Brew anyway), or the plain warnings list opened from the status slot (Back only).
//
// Functions kept from the EEZ Brew screen (eez/actions.cpp and the widget tree):
//   start button short click -> actions::brewStart      long press (flush, released on lift) -> Flush control
//   mode switch long press (tare) -> "Tare" link        Smart Dose cup / portafilter / hand -> actions::setDose
//   profile select button -> name row                   settings button -> Adjust control
//   temp / time / weight - and + -> adjust rows          remove volumetric -> "by time"
//   save / accept / save as new (disabled when clean)   warnings widget -> status slot
//   confirm dialog back / ignore -> overlay              menu icon -> swipe up (spec 4)
#include "ScreenKit.h"

#include <cstdint>
#include <cstring>

namespace anita {

namespace {

const char *const DEG_C = "\xC2\xB0" "C";

// ---- Layout. Text tops come from baselines measured on the mockups, so they hold for any font metrics. ----
constexpr lv_coord_t NAME_TOP = 66;
// Spec 4.3 says 300, but at y 66 to 106 the content circle (r 200) is only about 250 px wide: name + chevron
// stay within 254 px so a long name never reaches the arc band.
constexpr lv_coord_t NAME_MAX_W = 236;
constexpr lv_coord_t NAME_HIT_X = 90; // tap row x 90..390, y 56..112
constexpr lv_coord_t NAME_HIT_Y = 56;
constexpr lv_coord_t NAME_HIT_W = 300;
constexpr lv_coord_t NAME_HIT_H = 56;
constexpr lv_coord_t CHEVRON_BOX = 24; // ChevronDown drawn in a 24 px box is 10 px wide, 5 px tall
constexpr lv_coord_t CHEVRON_W = 10;
constexpr lv_coord_t CHEVRON_GAP = 8;
constexpr lv_coord_t CHEVRON_ABOVE_BASELINE = 11;

constexpr lv_coord_t HERO_BASELINE = 221;      // "36" at top 124 in the mockup (CSS line box)
constexpr lv_coord_t SECONDARY_BASELINE = 268; // "30 s at 93 °C" at top 246
constexpr lv_coord_t SECONDARY_GAP = 9;
constexpr lv_coord_t SCALE_BASELINE = 312;     // scale line at top 290
constexpr lv_coord_t SCALE_ICON = 24; // glyph box; the scale glyph itself is 20 px wide
constexpr lv_coord_t SCALE_ICON_GAP = 4;
constexpr lv_coord_t TARE_LEFT = 270;
constexpr lv_coord_t WEIGHT_TARE_GAP = 14;
constexpr lv_coord_t DOSE_ICON = 24;
constexpr lv_coord_t DOSE_GAP = 16; // right of "Tare"
constexpr lv_coord_t DOSE_HIT_W = 48;
constexpr lv_coord_t DOSE_HIT_H = 60;
constexpr lv_coord_t GLYPH_ABOVE_BASELINE = 7; // small glyphs sit on the x-height of the line

constexpr lv_coord_t CONTROL_Y = 380;
constexpr lv_coord_t CAPTION_TOP = 420;
constexpr uint32_t SWIPE_HINT_MS = 4000;

constexpr lv_coord_t ADJUST_TITLE_TOP = 62;
constexpr lv_coord_t ADJUST_TITLE_MAX_W = 220; // spec 300; the circle is about 230 px wide at y 62 to 84
constexpr lv_coord_t TEMP_ROW_Y = 150;
constexpr lv_coord_t TARGET_ROW_Y = 246;
constexpr lv_coord_t ROW_BASELINE_BELOW_CENTER = 12; // digits of the title font centred on the row
constexpr lv_coord_t STEP_LEFT_X = 112;
constexpr lv_coord_t STEP_RIGHT_X = 368;
constexpr lv_coord_t STOP_BY_TOP = 282;
constexpr lv_coord_t ADJUST_CONTROL_Y = 372;
constexpr lv_coord_t ADJUST_CAPTION_TOP = 410;

constexpr lv_coord_t OVERLAY_TITLE_TOP = 104;
constexpr int OVERLAY_ROWS = 4; // more warnings collapse into "and N more"
constexpr lv_coord_t ROW_FIRST_TOP = 190;
constexpr lv_coord_t ROW_PITCH = 44;
constexpr lv_coord_t ROW_LEFT = 118;
constexpr lv_coord_t ROW_LEFT_MIN = 64;
constexpr lv_coord_t ROW_RIGHT_MAX = 416; // content circle at the lowest row
constexpr lv_coord_t ROW_ICON_DX = 2;
constexpr lv_coord_t ROW_TEXT_DX = 40; // 24 px glyph, 12 px gap (plus the mockup's 2 + 2 px side bearing)
constexpr lv_coord_t ROW_ICON = 24;
constexpr lv_coord_t ROW_TEXT_MAX_W = 300;

lv_coord_t ascentOf(const lv_font_t *font) { return static_cast<lv_coord_t>(font->line_height - font->base_line); }

// Text box top that puts the font's baseline on y.
lv_coord_t topFor(const lv_font_t *font, lv_coord_t baseline) { return static_cast<lv_coord_t>(baseline - ascentOf(font)); }

lv_coord_t textWidth(const lv_font_t *font, const char *text) {
    if (text == nullptr || text[0] == '\0')
        return 0;
    lv_point_t size;
    lv_txt_get_size(&size, text, font, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
    return size.x;
}

// Hero and adjust targets: whole numbers without decimals ("36"), others with one ("36.5").
const char *fmtTarget(char *buf, size_t len, float value) {
    return fmtNum(buf, len, value, std::fabs(value - std::round(value)) < 0.05f ? 0 : 1);
}

const char *sentenceFor(Warning warning) {
    switch (warning) {
    case Warning::Water:
        return "The water tank is low";
    case Warning::Flush:
        return "A flush is recommended";
    case Warning::Switch:
        return "The steam switch is on";
    case Warning::ScaleConnected:
        return "The scale is not connected";
    case Warning::ScaleBattery:
        return "The scale battery is low";
    case Warning::Temperature:
        return "The temperature is not stable yet";
    case Warning::Clean:
        return "Cleaning is due";
    default:
        return "";
    }
}

// Order of WarningManager (and of the old confirm dialog's warnings.labels).
const Warning WARNING_ORDER[] = {Warning::Water,        Warning::Flush,       Warning::Switch, Warning::ScaleConnected,
                                 Warning::ScaleBattery, Warning::Temperature, Warning::Clean};
constexpr int WARNING_COUNT = static_cast<int>(sizeof(WARNING_ORDER) / sizeof(WARNING_ORDER[0]));

// Shows a label's pressed fill while another (hit) object is pressed, as TextLink does for its word.
void mirrorPressCb(lv_event_t *e) {
    auto *target = static_cast<lv_obj_t *>(lv_event_get_user_data(e));
    if (lv_event_get_code(e) == LV_EVENT_PRESSED)
        lv_obj_add_state(target, LV_STATE_PRESSED);
    else
        lv_obj_clear_state(target, LV_STATE_PRESSED);
}

void mirrorPress(lv_obj_t *hit, lv_obj_t *target) {
    lv_obj_add_style(target, const_cast<lv_style_t *>(&theme::styles().pressed), LV_STATE_PRESSED);
    lv_obj_add_event_cb(hit, mirrorPressCb, LV_EVENT_PRESSED, target);
    lv_obj_add_event_cb(hit, mirrorPressCb, LV_EVENT_RELEASED, target);
    lv_obj_add_event_cb(hit, mirrorPressCb, LV_EVENT_PRESS_LOST, target);
}

// Full-screen container: placeCentered() and ActionCircle captions assume a 480 px wide parent.
lv_obj_t *layer(lv_obj_t *parent) {
    lv_obj_t *obj = theme::box(parent);
    lv_obj_set_size(obj, theme::SCREEN_SIZE, theme::SCREEN_SIZE);
    lv_obj_set_pos(obj, 0, 0);
    return obj;
}

// A label kept on one line of at most maxW px: longer text is cut at a character boundary and ends with the
// ellipsis glyph (U+2026, in every text font). Cutting here instead of LVGL's LONG_DOT keeps the label's width equal to
// what is drawn (the chevron after the profile name needs it) and the text box a single line.
struct OneLine {
    lv_obj_t *label = nullptr;
    char source[72] = ""; // the requested text (the label may hold a shortened copy)
    lv_coord_t width = 0; // drawn width

    void create(lv_obj_t *parent, const lv_style_t *style) { label = theme::label(parent, style, ""); }

    // Returns true when the text changed (the caller then re-places the label).
    bool set(const char *text, lv_coord_t maxW) {
        if (label == nullptr || text == nullptr || strcmp(source, text) == 0)
            return false;
        copyText(source, text);
        const lv_font_t *font = lv_obj_get_style_text_font(label, LV_PART_MAIN);
        static const char ELLIPSIS[] = "\xE2\x80\xA6";
        char shown[sizeof(source) + sizeof(ELLIPSIS)];
        copyText(shown, source);
        lv_coord_t w = textWidth(font, shown);
        size_t len = strlen(source);
        while (w > maxW && len > 0) {
            do {
                len--; // back to the previous UTF-8 character start
            } while (len > 0 && (static_cast<unsigned char>(source[len]) & 0xC0) == 0x80);
            size_t end = len;
            while (end > 0 && source[end - 1] == ' ')
                end--;
            memcpy(shown, source, end);
            memcpy(shown + end, ELLIPSIS, sizeof(ELLIPSIS));
            w = textWidth(font, shown);
        }
        lv_label_set_text(label, shown);
        width = w;
        return true;
    }
};

class BrewScreen;
BrewScreen *g_active = nullptr; // the live Brew screen, for the plain-function callbacks (Action, WordChoice)

class BrewScreen : public Screen {
  public:
    ~BrewScreen() override {
        if (g_active == this)
            g_active = nullptr;
    }

    void create(lv_obj_t *root, const ViewModel &) override {
        g_active = this;
        createReady(root);
        createAdjust(root);
        slot_.create(root, onSlotTap);
        createOverlay(root);
    }

    void update(const ViewModel &vm) override {
        const bool adjust = vm.ui.brewAdjust;
        // The brew stops by weight when the profile has a weight target and a scale is there (Controller::activate).
        const bool byWeight = vm.selected.volumetric && vm.system.volumetricAvailable;
        byWeight_ = byWeight;
        flushRunning_ = vm.brew.active && vm.brew.isUtility;
        warnings_ = vm.warnings;

        theme::setVisible(ready_, !adjust);
        theme::setVisible(adjust_, adjust);
        if (adjust)
            updateAdjust(vm, byWeight);
        else
            updateReady(vm, byWeight);
        slot_.update(vm);

        Overlay mode = overlay_;
        if (vm.ui.brewConfirmVisible)
            mode = Overlay::Confirm;
        else if (mode == Overlay::Confirm)
            mode = Overlay::None; // answered elsewhere (web UI, another client) or brewing started
        if (mode == Overlay::List && !vm.warnings.any())
            mode = Overlay::None;
        showOverlay(mode);
    }

    void destroy() override {
        if (hintTimer_ != nullptr) {
            lv_timer_del(hintTimer_);
            hintTimer_ = nullptr;
        }
        if (g_active == this)
            g_active = nullptr;
    }

    // Spec 4.3: temperature ok with the index at the profile temperature; pressure ok with an empty value and the
    // index at the profile's main pressure target. No pressure sensor: the right scale is idle.
    void updateArcs(const ViewModel &vm, SideArcs &arcs) override {
        arcs.temperature.setMode(SideScale::Mode::Ok);
        arcs.temperature.setValue(vm.boiler.currentTemp);
        // Animate the index only while the user is changing the temperature (spec 2.5).
        arcs.temperature.setSetpoint(vm.boiler.targetTemp, vm.ui.brewAdjust);
        if (!vm.system.pressureAvailable) {
            arcs.pressure.setMode(SideScale::Mode::Idle);
            arcs.pressure.setValue(0);
            arcs.pressure.setSetpoint(NAN);
            return;
        }
        arcs.pressure.setMode(SideScale::Mode::Ok);
        arcs.pressure.setValue(vm.brew.active ? vm.boiler.currentPressure : 0.0f);
        arcs.pressure.setSetpoint(vm.selected.mainPressure > 0.0f ? vm.selected.mainPressure : NAN);
    }

    // The confirmation needs an answer (Back or Brew anyway) before the panel moves on.
    bool swipeUpOpensMenu(const ViewModel &vm) const override { return !vm.ui.brewConfirmVisible; }

  private:
    enum class Overlay : uint8_t { None, Confirm, List };

    // ---------------------------------------------------------------- ready (4.3)

    void createReady(lv_obj_t *root) {
        const theme::Styles &s = theme::styles();
        ready_ = layer(root);

        // Profile name + chevron; the whole row opens the picker (old profileSelectButton, onProfileSelect).
        lv_obj_t *nameHit = theme::box(ready_);
        lv_obj_set_size(nameHit, NAME_HIT_W, NAME_HIT_H);
        lv_obj_set_pos(nameHit, NAME_HIT_X, NAME_HIT_Y);
        onClick(nameHit, actions::profilesScreen);
        name_.create(ready_, &s.title);
        lv_obj_set_y(name_.label, NAME_TOP);
        mirrorPress(nameHit, name_.label);
        chevron_ = glyphIcon(ready_, Glyph::ChevronDown, CHEVRON_BOX, theme::ROAST);
        lv_obj_set_y(chevron_,
                     static_cast<lv_coord_t>(NAME_TOP + ascentOf(theme::FONT_TITLE) - CHEVRON_ABOVE_BASELINE - CHEVRON_BOX / 2));
        theme::setVisible(chevron_, false);

        hero_.create(ready_, &s.hero, &s.unit, theme::CENTER, topFor(theme::FONT_HERO, HERO_BASELINE));

        // Secondary line: [about] [30 s | 36 g] at [93 °C], figures in Fraunces 26 with haze Nunito units.
        about_ = theme::label(ready_, &s.label, "about");
        at_ = theme::label(ready_, &s.label, "at");
        aboutW_ = textWidth(theme::FONT_LABEL, "about");
        atW_ = textWidth(theme::FONT_LABEL, "at");
        lv_obj_set_y(about_, topFor(theme::FONT_LABEL, SECONDARY_BASELINE));
        lv_obj_set_y(at_, topFor(theme::FONT_LABEL, SECONDARY_BASELINE));
        figure(first_, ready_, SECONDARY_BASELINE);
        figure(temp_, ready_, SECONDARY_BASELINE);

        // Scale line: glyph, live weight (ink), "Tare" (old long press on the mode switch), Smart Dose glyph.
        const lv_coord_t glyphCenterY = static_cast<lv_coord_t>(SCALE_BASELINE - GLYPH_ABOVE_BASELINE);
        scaleIcon_ = glyphIcon(ready_, Glyph::Scale, SCALE_ICON, theme::ROAST);
        lv_obj_set_y(scaleIcon_, static_cast<lv_coord_t>(glyphCenterY - SCALE_ICON / 2));
        figure(weight_, ready_, SCALE_BASELINE);
        weight_.setColor(theme::INK);
        tare_.create(ready_, "Tare", TARE_LEFT, topFor(theme::FONT_LABEL, SCALE_BASELINE), actions::tare);

        const lv_coord_t doseLeft = static_cast<lv_coord_t>(TARE_LEFT + tare_.width() + DOSE_GAP);
        doseHit_ = theme::box(ready_);
        lv_obj_set_size(doseHit_, DOSE_HIT_W, DOSE_HIT_H);
        lv_obj_set_pos(doseHit_, static_cast<lv_coord_t>(doseLeft - (DOSE_HIT_W - DOSE_ICON) / 2),
                       static_cast<lv_coord_t>(glyphCenterY - DOSE_HIT_H / 2));
        onClick(doseHit_, actions::setDose);
        doseIcon_ = glyphIcon(doseHit_, Glyph::Cup, DOSE_ICON, theme::INK);
        lv_obj_set_pos(doseIcon_, (DOSE_HIT_W - DOSE_ICON) / 2, (DOSE_HIT_H - DOSE_ICON) / 2);
        lv_obj_set_style_radius(doseIcon_, LV_RADIUS_CIRCLE, LV_PART_MAIN);
        mirrorPress(doseHit_, doseIcon_);
        theme::setVisible(doseHit_, false);
        // Smart Dose waiting for its accessory: a sentence instead of the old blinking icon.
        doseMsg_ = theme::label(ready_, &s.label, "");
        theme::placeCentered(doseMsg_, topFor(theme::FONT_LABEL, SCALE_BASELINE));
        theme::setVisible(doseMsg_, false);

        // Controls. Flush is its own control: a tap flushes for the configured time; a long press flushes until the
        // finger lifts (the old long press on the start button, needed for the "0 s = hold" flush setting).
        flush_.create(ready_, ActionCircle::Kind::Secondary, 150, CONTROL_Y, Glyph::Flush, "Flush", nullptr, CAPTION_TOP);
        lv_obj_add_event_cb(flush_.obj(), flushEventCb, LV_EVENT_SHORT_CLICKED, this);
        lv_obj_add_event_cb(flush_.obj(), flushEventCb, LV_EVENT_LONG_PRESSED, this);
        // Short click only (spec 4.3: no long press any more). LV_EVENT_CLICKED would also fire after a hold, so a
        // finger held on play out of the old hold-to-flush habit would start a shot on release.
        brew_.create(ready_, ActionCircle::Kind::Primary, theme::CENTER, CONTROL_Y, Glyph::Play);
        lv_obj_add_event_cb(brew_.obj(), brewEventCb, LV_EVENT_SHORT_CLICKED, nullptr);
        adjustBtn_.create(ready_, ActionCircle::Kind::Secondary, 330, CONTROL_Y, Glyph::Adjust, "Adjust", actions::adjust,
                          CAPTION_TOP);

        // First-run "Swipe up for the menu" in the caption row (replaces the old touch icon), for 4 s.
        hint_ = theme::label(ready_, &s.label, "Swipe up for the menu");
        theme::placeCentered(hint_, CAPTION_TOP);
        theme::setVisible(hint_, false);
    }

    // Figure numeral (Fraunces 26 roast) with a haze Nunito 18 unit, baseline on y.
    static void figure(Numeral &n, lv_obj_t *parent, lv_coord_t baseline) {
        const theme::Styles &s = theme::styles();
        n.create(parent, &s.figure, &s.label, theme::CENTER, topFor(theme::FONT_FIGURE, baseline));
        lv_obj_set_style_text_color(n.unitLabel(), theme::HAZE, LV_PART_MAIN);
    }

    void updateReady(const ViewModel &vm, bool byWeight) {
        const bool valid = vm.selected.valid;
        if (name_.set(valid ? vm.selected.name : "", NAME_MAX_W))
            layoutName();

        char num[16];
        if (byWeight)
            hero_.set(fmtTarget(num, sizeof(num), vm.selected.targetWeight), "g");
        else
            hero_.set(fmtTarget(num, sizeof(num), vm.selected.durationS), "s");
        hero_.setVisible(valid);

        updateSecondary(vm, byWeight);
        updateScaleLine(vm);

        flush_.setGlyph(flushRunning_ ? Glyph::Stop : Glyph::Flush);
        flush_.setCaption(flushRunning_ ? "Stop" : "Flush");
        updateHint(vm);
    }

    // Name and chevron centred as a group; the chevron sits 8 px after the (possibly shortened) name.
    void layoutName() {
        const bool any = name_.width > 0;
        const lv_coord_t group = static_cast<lv_coord_t>(name_.width + (any ? CHEVRON_GAP + CHEVRON_W : 0));
        const lv_coord_t x = static_cast<lv_coord_t>(theme::CENTER - group / 2);
        lv_obj_set_x(name_.label, x);
        lv_obj_set_x(chevron_, static_cast<lv_coord_t>(x + name_.width + CHEVRON_GAP - (CHEVRON_BOX - CHEVRON_W) / 2));
        theme::setVisible(chevron_, any);
    }

    // "30 s at 93 °C" when the hero is the weight; "about 36 g at 93 °C" when the hero is the time of a profile
    // with a weight target (no scale); "at 93 °C" under a time-only profile's hero.
    void updateSecondary(const ViewModel &vm, bool byWeight) {
        const bool valid = vm.selected.valid;
        const bool aboutWeight = !byWeight && vm.selected.targetWeight > 0.0f;
        const bool first = byWeight || aboutWeight;
        char a[16];
        char b[16];
        if (byWeight)
            first_.set(fmtTarget(a, sizeof(a), vm.selected.durationS), "s");
        else if (aboutWeight)
            first_.set(fmtTarget(a, sizeof(a), vm.selected.targetWeight), "g");
        temp_.set(fmtNum(b, sizeof(b), vm.selected.temperature, 0), DEG_C);

        theme::setVisible(about_, valid && aboutWeight);
        first_.setVisible(valid && first);
        theme::setVisible(at_, valid);
        temp_.setVisible(valid);
        if (!valid)
            return;

        const lv_coord_t firstW = first ? first_.width() : 0;
        lv_coord_t total = static_cast<lv_coord_t>(atW_ + SECONDARY_GAP + temp_.width());
        if (first)
            total = static_cast<lv_coord_t>(total + firstW + SECONDARY_GAP);
        if (aboutWeight)
            total = static_cast<lv_coord_t>(total + aboutW_ + SECONDARY_GAP);
        lv_coord_t x = static_cast<lv_coord_t>(theme::CENTER - total / 2);
        const lv_coord_t numTop = topFor(theme::FONT_FIGURE, SECONDARY_BASELINE);
        if (aboutWeight) {
            moveX(about_, aboutX_, x);
            x = static_cast<lv_coord_t>(x + aboutW_ + SECONDARY_GAP);
        }
        if (first) {
            moveNumeral(first_, firstCx_, static_cast<lv_coord_t>(x + firstW / 2), numTop);
            x = static_cast<lv_coord_t>(x + firstW + SECONDARY_GAP);
        }
        moveX(at_, atX_, x);
        x = static_cast<lv_coord_t>(x + atW_ + SECONDARY_GAP);
        moveNumeral(temp_, tempCx_, static_cast<lv_coord_t>(x + temp_.width() / 2), numTop);
    }

    void updateScaleLine(const ViewModel &vm) {
        const bool show = vm.system.scaleAvailable;
        const bool waiting = show && vm.scale.doseWaiting;
        const bool reading = show && !waiting;
        const bool dose = reading && vm.scale.doseState != 0;
        theme::setVisible(scaleIcon_, reading);
        weight_.setVisible(reading);
        tare_.setVisible(reading);
        theme::setVisible(doseHit_, dose);
        theme::setVisible(doseMsg_, waiting);

        if (waiting)
            theme::setText(doseMsg_, vm.scale.doseState == 3 ? "Place the portafilter on the scale" : "Place the cup on the scale");

        if (reading) {
            char num[16];
            const float grams = std::fabs(vm.scale.weight) < 0.05f ? 0.0f : vm.scale.weight; // no "-0.0"
            weight_.set(fmtNum(num, sizeof(num), grams, 1), "g");
            // "Tare" stays put; the weight and its glyph grow to the left.
            const lv_coord_t w = weight_.width();
            if (w != weightW_) {
                weightW_ = w;
                const lv_coord_t right = static_cast<lv_coord_t>(TARE_LEFT - WEIGHT_TARE_GAP);
                weight_.setPos(static_cast<lv_coord_t>(right - w / 2), topFor(theme::FONT_FIGURE, SCALE_BASELINE));
                lv_obj_set_x(scaleIcon_, static_cast<lv_coord_t>(right - w - SCALE_ICON_GAP - SCALE_ICON));
            }
        }

        if (dose) {
            // Cup = 1, hand (manual) = 2, portafilter = 3. Cup and portafilter are disabled until a dose can be
            // taken; the hand is always active (as the old disabledState bindings).
            const int state = vm.scale.doseState;
            const Glyph glyph = state == 1 ? Glyph::Cup : state == 3 ? Glyph::Portafilter : Glyph::Hand;
            const bool enabled = state == 2 || vm.scale.doseAvailable;
            setGlyphIcon(doseIcon_, glyph, enabled ? theme::INK : theme::GRAD);
            if (enabled != doseEnabled_) {
                doseEnabled_ = enabled;
                if (enabled)
                    lv_obj_add_flag(doseHit_, LV_OBJ_FLAG_CLICKABLE);
                else
                    lv_obj_clear_flag(doseHit_, LV_OBJ_FLAG_CLICKABLE);
            }
        }
    }

    void updateHint(const ViewModel &vm) {
        if (!vm.ui.swipeHint || hintShown_)
            return;
        hintShown_ = true;
        setHintVisible(true);
        hintTimer_ = lv_timer_create(hintTimerCb, SWIPE_HINT_MS, this);
        lv_timer_set_repeat_count(hintTimer_, 1); // LVGL deletes it after the one run
    }

    void setHintVisible(bool visible) {
        theme::setVisible(hint_, visible);
        theme::setVisible(flush_.caption(), !visible);
        theme::setVisible(adjustBtn_.caption(), !visible);
    }

    static void hintTimerCb(lv_timer_t *timer) {
        auto *self = static_cast<BrewScreen *>(timer->user_data);
        self->hintTimer_ = nullptr;
        self->setHintVisible(false);
    }

    static void brewEventCb(lv_event_t *) { actions::brewStart(); }

    // Tap: flush for the configured duration, "Hold" until Stop (or stop a running flush). Long press: flush until
    // the finger lifts (AnitaUI releases it on pointer lift, GM-201); the press is then swallowed so the finger,
    // still down when the Status screen appears, cannot press anything there.
    static void flushEventCb(lv_event_t *e) {
        auto *self = static_cast<BrewScreen *>(lv_event_get_user_data(e));
        if (lv_event_get_code(e) == LV_EVENT_SHORT_CLICKED) {
            if (self->flushRunning_)
                actions::brewCancel();
            else
                actions::flushTap();
            return;
        }
        if (self->flushRunning_)
            return;
        lv_indev_t *indev = lv_indev_get_act();
        if (indev != nullptr)
            lv_indev_wait_release(indev);
        actions::flush();
    }

    // ---------------------------------------------------------------- adjust (4.4)

    void createAdjust(lv_obj_t *root) {
        const theme::Styles &s = theme::styles();
        adjust_ = layer(root);
        theme::setVisible(adjust_, false);

        title_.create(adjust_, &s.state);
        lv_obj_set_y(title_.label, ADJUST_TITLE_TOP);

        using Kind = ActionCircle::Kind;
        tempLower_.create(adjust_, Kind::Secondary, STEP_LEFT_X, TEMP_ROW_Y, Glyph::Minus, nullptr, actions::brewTempLower);
        tempRaise_.create(adjust_, Kind::Secondary, STEP_RIGHT_X, TEMP_ROW_Y, Glyph::Plus, nullptr, actions::brewTempRaise);
        stepValue(tempValue_, TEMP_ROW_Y);
        targetLower_.create(adjust_, Kind::Secondary, STEP_LEFT_X, TARGET_ROW_Y, Glyph::Minus, nullptr,
                            actions::brewTargetLower);
        targetRaise_.create(adjust_, Kind::Secondary, STEP_RIGHT_X, TARGET_ROW_Y, Glyph::Plus, nullptr,
                            actions::brewTargetRaise);
        stepValue(targetValue_, TARGET_ROW_Y);

        static const char *const STOP_BY[] = {"Stop by weight", "by time"};
        stopBy_.create(adjust_, STOP_BY, 2, theme::CENTER, STOP_BY_TOP, onStopBy);

        save_.create(adjust_, Kind::Secondary, 156, ADJUST_CONTROL_Y, Glyph::Save, "Save", actions::profileSave,
                     ADJUST_CAPTION_TOP);
        accept_.create(adjust_, Kind::Primary, theme::CENTER, ADJUST_CONTROL_Y, Glyph::Check, nullptr, actions::adjustAccept);
        saveNew_.create(adjust_, Kind::Secondary, 324, ADJUST_CONTROL_Y, Glyph::SaveNew, "Save as new",
                        actions::profileSaveAsNew, ADJUST_CAPTION_TOP);
    }

    // Title-size value with a haze label unit, digits centred on the row's centre line.
    void stepValue(Numeral &n, lv_coord_t rowY) {
        const theme::Styles &s = theme::styles();
        n.create(adjust_, &s.title, &s.label, theme::CENTER,
                 topFor(theme::FONT_TITLE, static_cast<lv_coord_t>(rowY + ROW_BASELINE_BELOW_CENTER)));
        lv_obj_set_style_text_color(n.unitLabel(), theme::HAZE, LV_PART_MAIN);
    }

    void updateAdjust(const ViewModel &vm, bool byWeight) {
        char text[sizeof(vm.selected.name) + 8];
        snprintf(text, sizeof(text), "Adjust %s", vm.selected.name);
        if (title_.set(text, ADJUST_TITLE_MAX_W))
            lv_obj_set_x(title_.label, static_cast<lv_coord_t>(theme::CENTER - title_.width / 2));

        char num[16];
        // The old screen showed boiler.target_temperature here (the selected profile's temperature in brew mode).
        tempValue_.set(fmtNum(num, sizeof(num), vm.boiler.targetTemp, 0), DEG_C);
        // Weight with one decimal (raise / lower step 1 g), time in whole seconds (step 1 s).
        if (byWeight)
            targetValue_.set(fmtNum(num, sizeof(num), vm.selected.targetWeight, 1), "g");
        else
            targetValue_.set(fmtNum(num, sizeof(num), vm.selected.durationS, 0), "s");

        // Only while the profile stops by weight (as the old remove-volumetric button): "by weight" cannot be chosen
        // back on the panel, so on a time-only profile the words would be a dead control.
        stopBy_.setVisible(vm.system.volumetricAvailable && byWeight);
        stopBy_.setSelected(byWeight ? 0 : 1);

        save_.setEnabled(vm.selected.dirty);
        saveNew_.setEnabled(vm.selected.dirty);
    }

    // "Stop by weight" / "by time". Choosing "by time" drops the weight target from the profile (the old remove
    // volumetric button, onVolumetricDelete; the profile becomes dirty). A time-only profile has no weight target
    // the panel could restore, so "by weight" only applies once one exists (set it in the web profile editor).
    static void onStopBy(int index) {
        BrewScreen *self = g_active;
        if (self == nullptr)
            return;
        if (index == 1 && self->byWeight_) {
            self->stopBy_.setSelected(1);
            actions::volumetricDelete();
        }
    }

    // ---------------------------------------------------------------- overlay (4.5, status slot list)

    void createOverlay(lv_obj_t *root) {
        const theme::Styles &s = theme::styles();
        overlayBox_ = layer(root);
        lv_obj_add_style(overlayBox_, const_cast<lv_style_t *>(&s.screen), LV_PART_MAIN); // opaque paper
        lv_obj_add_flag(overlayBox_, LV_OBJ_FLAG_CLICKABLE); // swallow taps meant for the controls below
        theme::setVisible(overlayBox_, false);

        overlayTitle_ = theme::label(overlayBox_, &s.title, "Brew anyway?");
        theme::placeCentered(overlayTitle_, OVERLAY_TITLE_TOP);

        for (int i = 0; i < OVERLAY_ROWS; i++) {
            const lv_coord_t top = static_cast<lv_coord_t>(ROW_FIRST_TOP + i * ROW_PITCH);
            rowIcon_[i] = glyphIcon(overlayBox_, Glyph::Alert, ROW_ICON, theme::RUST);
            // Glyph centred on the x-height of the sentence.
            lv_obj_set_y(rowIcon_[i], static_cast<lv_coord_t>(top + ascentOf(theme::FONT_LABEL) - GLYPH_ABOVE_BASELINE -
                                                              ROW_ICON / 2));
            rowText_[i].create(overlayBox_, &s.label);
            lv_obj_set_style_text_color(rowText_[i].label, theme::INK, LV_PART_MAIN);
            lv_obj_set_y(rowText_[i].label, top);
            theme::setVisible(rowIcon_[i], false);
            theme::setVisible(rowText_[i].label, false);
        }

        using Kind = ActionCircle::Kind;
        confirmBack_.create(overlayBox_, Kind::Secondary, 170, CONTROL_Y, Glyph::ChevronLeft, "Back", actions::warningBack,
                            CAPTION_TOP);
        brewAnyway_.create(overlayBox_, Kind::Primary, 310, CONTROL_Y, Glyph::Play, "Brew anyway", actions::warningIgnore,
                           CAPTION_TOP);
        listBack_.create(overlayBox_, Kind::Secondary, theme::CENTER, CONTROL_Y, Glyph::ChevronLeft, "Back", onListBack,
                         CAPTION_TOP);
        listBack_.setVisible(false);
    }

    void showOverlay(Overlay mode) {
        overlay_ = mode;
        theme::setVisible(overlayBox_, mode != Overlay::None);
        if (mode == Overlay::None)
            return;
        theme::setText(overlayTitle_, mode == Overlay::Confirm ? "Brew anyway?" : "Warnings");
        confirmBack_.setVisible(mode == Overlay::Confirm);
        brewAnyway_.setVisible(mode == Overlay::Confirm);
        listBack_.setVisible(mode == Overlay::List);
        fillRows(warnings_);
    }

    // Errors (they asked for the confirmation) first, then plain warnings; at most four rows.
    void fillRows(const WarningsVM &w) {
        Warning list[WARNING_COUNT];
        bool error[WARNING_COUNT];
        int n = 0;
        for (int pass = 0; pass < 2; pass++) {
            for (Warning warning : WARNING_ORDER) {
                const bool match = pass == 0 ? w.isError(warning) : w.active(warning) && !w.isError(warning);
                if (!match)
                    continue;
                list[n] = warning;
                error[n] = pass == 0;
                n++;
            }
        }
        const int shown = n <= OVERLAY_ROWS ? n : OVERLAY_ROWS - 1;
        lv_coord_t widest = 0;
        for (int r = 0; r < OVERLAY_ROWS; r++) {
            const bool sentence = r < shown;
            const bool more = !sentence && r == shown && n > shown;
            theme::setVisible(rowIcon_[r], sentence);
            theme::setVisible(rowText_[r].label, sentence || more);
            if (sentence) {
                setGlyphIcon(rowIcon_[r], StatusSlot::glyphFor(list[r]), error[r] ? theme::RUST : theme::ROAST);
                rowText_[r].set(sentenceFor(list[r]), ROW_TEXT_MAX_W);
            } else if (more) {
                char text[24];
                snprintf(text, sizeof(text), "and %d more", n - shown);
                rowText_[r].set(text, ROW_TEXT_MAX_W);
            }
            if (sentence != rowSentence_[r]) {
                rowSentence_[r] = sentence;
                lv_obj_set_style_text_color(rowText_[r].label, sentence ? theme::INK : theme::ROAST, LV_PART_MAIN);
            }
            if (sentence || more)
                widest = LV_MAX(widest, static_cast<lv_coord_t>(ROW_TEXT_DX + rowText_[r].width));
        }
        // Rows start at x 118 (spec); a long sentence moves the block left so it stays inside the content circle.
        const lv_coord_t left = LV_MAX(ROW_LEFT_MIN, LV_MIN(ROW_LEFT, static_cast<lv_coord_t>(ROW_RIGHT_MAX - widest)));
        if (left != rowLeft_) {
            rowLeft_ = left;
            for (int r = 0; r < OVERLAY_ROWS; r++) {
                lv_obj_set_x(rowIcon_[r], static_cast<lv_coord_t>(left + ROW_ICON_DX));
                lv_obj_set_x(rowText_[r].label, static_cast<lv_coord_t>(left + ROW_TEXT_DX));
            }
        }
    }

    // Status slot tap: the active warnings, with only Back.
    static void onSlotTap() {
        BrewScreen *self = g_active;
        if (self != nullptr && self->overlay_ == Overlay::None && self->warnings_.any())
            self->showOverlay(Overlay::List);
    }

    static void onListBack() {
        BrewScreen *self = g_active;
        if (self != nullptr && self->overlay_ == Overlay::List)
            self->showOverlay(Overlay::None);
    }

    // ---------------------------------------------------------------- helpers

    static void moveX(lv_obj_t *obj, lv_coord_t &cache, lv_coord_t x) {
        if (cache == x)
            return;
        cache = x;
        lv_obj_set_x(obj, x);
    }

    static void moveNumeral(Numeral &n, lv_coord_t &cache, lv_coord_t centerX, lv_coord_t top) {
        if (cache == centerX)
            return;
        cache = centerX;
        n.setPos(centerX, top);
    }

    // State shared with the callbacks
    bool byWeight_ = false;
    bool flushRunning_ = false;
    WarningsVM warnings_;
    Overlay overlay_ = Overlay::None;

    // Ready
    lv_obj_t *ready_ = nullptr;
    OneLine name_;
    lv_obj_t *chevron_ = nullptr;
    Numeral hero_;
    lv_obj_t *about_ = nullptr;
    lv_obj_t *at_ = nullptr;
    lv_coord_t aboutW_ = 0;
    lv_coord_t atW_ = 0;
    lv_coord_t aboutX_ = LV_COORD_MIN;
    lv_coord_t atX_ = LV_COORD_MIN;
    Numeral first_;
    Numeral temp_;
    lv_coord_t firstCx_ = LV_COORD_MIN;
    lv_coord_t tempCx_ = LV_COORD_MIN;
    lv_obj_t *scaleIcon_ = nullptr;
    Numeral weight_;
    lv_coord_t weightW_ = -1;
    TextLink tare_;
    lv_obj_t *doseHit_ = nullptr;
    lv_obj_t *doseIcon_ = nullptr;
    bool doseEnabled_ = true;
    lv_obj_t *doseMsg_ = nullptr;
    ActionCircle flush_, brew_, adjustBtn_;
    lv_obj_t *hint_ = nullptr;
    bool hintShown_ = false;
    lv_timer_t *hintTimer_ = nullptr;

    // Adjust
    lv_obj_t *adjust_ = nullptr;
    OneLine title_;
    ActionCircle tempLower_, tempRaise_, targetLower_, targetRaise_;
    Numeral tempValue_;
    Numeral targetValue_;
    WordChoice stopBy_;
    ActionCircle save_, accept_, saveNew_;

    // Status slot and overlay
    StatusSlot slot_;
    lv_obj_t *overlayBox_ = nullptr;
    lv_obj_t *overlayTitle_ = nullptr;
    lv_obj_t *rowIcon_[OVERLAY_ROWS] = {};
    OneLine rowText_[OVERLAY_ROWS];
    bool rowSentence_[OVERLAY_ROWS] = {true, true, true, true}; // rows start in ink
    lv_coord_t rowLeft_ = LV_COORD_MIN;
    ActionCircle confirmBack_, brewAnyway_, listBack_;
};

} // namespace

std::unique_ptr<Screen> makeBrewScreen() { return std::unique_ptr<Screen>(new BrewScreen()); }

} // namespace anita
