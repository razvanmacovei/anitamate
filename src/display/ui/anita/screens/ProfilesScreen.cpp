// Profile picker (spec 4.13, screen-13-profiles.png). One profile at a time, built from fixed labels re-texted on
// each step (no lv_roller): previous name, selected name in a rust reading window, one-line description, caramel
// pressure curve, figures, next name, Select.
//
// Kept from the EEZ picker (NewProfileScreen): previous / next (taps on the neighbour names and swipes right /
// left), select (onProfileLoad), the "is current" mark (here: the reading-window ticks are rust when the previewed
// profile is the one in use, scale otherwise), the simple / pro preview (one curve for both; pro phases draw their
// pressure targets and ramps), the SD-card image with its detail toggle (tap the curve or the picture), and swipe
// up for the Menu.
#include "ScreenKit.h"

#include <cstring>

namespace anita {

namespace {

// The spec allows 300 px, but the reading-window ticks start at x 92 / end at x 388: 284 px keeps 4 px clear of them.
constexpr lv_coord_t NAME_MAX_W = 284;
// The previous name sits where the content circle is only about 250 px wide (top 68).
constexpr lv_coord_t NEIGHBOUR_MAX_W = 240;
constexpr lv_coord_t DESCRIPTION_MAX_W = 320;

constexpr lv_coord_t PREVIOUS_TOP = 68;
constexpr lv_coord_t NAME_TOP = 122;
constexpr lv_coord_t DESCRIPTION_TOP = 166;
constexpr lv_coord_t FIGURES_TOP = 278;
constexpr lv_coord_t NEXT_TOP = 326;
constexpr lv_coord_t FIGURE_GAP = 24;

// Neighbour rows: full-width hit objects 56 px tall around the name (spec: x 90 to 390, y 56 to 112).
constexpr lv_coord_t ROW_X1 = 90;
constexpr lv_coord_t ROW_X2 = 390;
constexpr lv_coord_t ROW_H = 56;

// Reading window: two 22 x 4 px ticks at x 70..92 and 388..410, centred on y 142.
constexpr lv_coord_t TICK_W = 22;
constexpr lv_coord_t TICK_H = 4;
constexpr lv_coord_t TICK_Y = 142;
constexpr lv_coord_t TICK_LEFT_X = 70;
constexpr lv_coord_t TICK_RIGHT_X = 388;

// Curve: x 150..330, y 206..262; 2 px grad baseline at the bottom, 0..10 bar.
constexpr lv_coord_t CURVE_X1 = 150;
constexpr lv_coord_t CURVE_X2 = 330;
constexpr lv_coord_t CURVE_Y1 = 206;
constexpr lv_coord_t CURVE_Y2 = 262;
constexpr lv_coord_t CURVE_BASE_Y = CURVE_Y2 - 1; // centre line of the 2 px baseline (y 260..261)
constexpr lv_coord_t CURVE_WIDTH = 3;             // spec 2.5 px; LVGL lines are whole pixels (as ShotChart)
constexpr float CURVE_MAX_BAR = 10.0f;

// SD-card picture: round, 112 px, centred at (240, 240). Downscaled once per picture from the 300 px file into
// a buffer of our own (no zoom at draw time) with the corners painted paper, so it draws as a plain opaque blit.
constexpr lv_coord_t IMAGE_D = 112;
constexpr lv_coord_t IMAGE_CY = 240;

// Tap target of the curve / picture swap (only when the profile has a picture).
constexpr lv_coord_t TOGGLE_X1 = 140;
constexpr lv_coord_t TOGGLE_X2 = 340;
constexpr lv_coord_t TOGGLE_Y1 = 188;
constexpr lv_coord_t TOGGLE_Y2 = 300;

// Sets a label's text only when it differs from what was last set (theme::setText fits it with an ellipsis; the
// cache skips that measuring when nothing changed).
template <size_t N> void setCached(lv_obj_t *label, char (&cache)[N], const char *text) {
    if (text == nullptr)
        text = "";
    if (strcmp(cache, text) == 0)
        return;
    copyText(cache, text);
    theme::setText(label, cache);
}

// One line only: a fixed height of one line, so a label never grows if a text should wrap.
void oneLine(lv_obj_t *label) {
    lv_obj_set_height(label, lv_font_get_line_height(lv_obj_get_style_text_font(label, LV_PART_MAIN)));
}

// "93" for whole values, "93.5" otherwise.
const char *fmtFigure(char *buf, size_t len, float value) {
    const float rounded = roundf(value);
    return fmtNum(buf, len, value, fabsf(value - rounded) < 0.05f ? 0 : 1);
}

lv_obj_t *hitArea(lv_obj_t *parent, lv_coord_t x1, lv_coord_t y1, lv_coord_t x2, lv_coord_t y2, Action action) {
    lv_obj_t *hit = lv_obj_create(parent);
    lv_obj_remove_style_all(hit);
    lv_obj_clear_flag(hit, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICK_FOCUSABLE);
    lv_obj_set_pos(hit, x1, y1);
    lv_obj_set_size(hit, x2 - x1, y2 - y1);
    onClick(hit, action);
    return hit;
}

// The neighbour name shows the pressed fill while its row is pressed (as ListMenu rows and TextLink).
void mirrorPress(lv_event_t *e) {
    const lv_event_code_t code = lv_event_get_code(e);
    auto *label = static_cast<lv_obj_t *>(lv_event_get_user_data(e));
    if (code == LV_EVENT_PRESSED)
        lv_obj_add_state(label, LV_STATE_PRESSED);
    else if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST)
        lv_obj_clear_state(label, LV_STATE_PRESSED);
}

lv_obj_t *tick(lv_obj_t *parent, lv_coord_t x) {
    lv_obj_t *obj = theme::box(parent);
    lv_obj_set_style_bg_color(obj, theme::RUST, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_radius(obj, TICK_H / 2, LV_PART_MAIN);
    lv_obj_set_size(obj, TICK_W, TICK_H);
    lv_obj_set_pos(obj, x, TICK_Y - TICK_H / 2);
    return obj;
}

class ProfilesScreen : public Screen {
  public:
    // destroy() normally frees the buffer; here the LVGL tree may already be gone, so only the memory is freed.
    ~ProfilesScreen() override { releaseImage(false); }

    void create(lv_obj_t *root, const ViewModel &vm) override {
        (void)vm;
        const theme::Styles &s = theme::styles();

        previous_ = neighbourLabel(root, PREVIOUS_TOP);
        name_ = theme::label(root, &s.title, "", NAME_MAX_W);
        oneLine(name_);
        theme::placeCentered(name_, NAME_TOP);
        description_ = theme::label(root, &s.label, "", DESCRIPTION_MAX_W);
        oneLine(description_);
        theme::placeCentered(description_, DESCRIPTION_TOP);
        next_ = neighbourLabel(root, NEXT_TOP);

        tickLeft_ = tick(root, TICK_LEFT_X);
        tickRight_ = tick(root, TICK_RIGHT_X);

        baseline_ = theme::box(root);
        lv_obj_set_style_bg_color(baseline_, theme::GRAD, LV_PART_MAIN);
        lv_obj_set_style_bg_opa(baseline_, LV_OPA_COVER, LV_PART_MAIN);
        lv_obj_set_pos(baseline_, CURVE_X1, CURVE_BASE_Y - 1);
        lv_obj_set_size(baseline_, CURVE_X2 - CURVE_X1, 2);

        curve_ = lv_line_create(root);
        lv_obj_remove_style_all(curve_);
        lv_obj_clear_flag(curve_, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_style_line_color(curve_, theme::CARAMEL, LV_PART_MAIN);
        lv_obj_set_style_line_width(curve_, CURVE_WIDTH, LV_PART_MAIN);
        lv_obj_set_style_line_rounded(curve_, true, LV_PART_MAIN);
        lv_obj_set_style_line_opa(curve_, LV_OPA_COVER, LV_PART_MAIN);
        lv_obj_set_pos(curve_, CURVE_X1, CURVE_Y1);
        lv_obj_add_flag(curve_, LV_OBJ_FLAG_HIDDEN);

        for (Numeral &figure : figures_) {
            figure.create(root, &s.figure, &s.label, theme::CENTER, FIGURES_TOP);
            figure.setVisible(false);
        }

        image_ = lv_img_create(root);
        lv_obj_remove_style_all(image_);
        lv_obj_clear_flag(image_, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_pos(image_, theme::CENTER - IMAGE_D / 2, IMAGE_CY - IMAGE_D / 2);
        lv_obj_set_size(image_, IMAGE_D, IMAGE_D);
        lv_obj_add_flag(image_, LV_OBJ_FLAG_HIDDEN);

        // Hit objects above the visuals; Select last so it wins where its 88 px area meets the next row.
        previousHit_ = neighbourHit(root, PREVIOUS_TOP, previous_, actions::previousProfile);
        nextHit_ = neighbourHit(root, NEXT_TOP, next_, actions::nextProfile);
        toggleHit_ = hitArea(root, TOGGLE_X1, TOGGLE_Y1, TOGGLE_X2, TOGGLE_Y2, actions::profileDetailToggle);
        lv_obj_add_flag(toggleHit_, LV_OBJ_FLAG_HIDDEN);
        select_.create(root, ActionCircle::Kind::Primary, theme::CENTER, 412, Glyph::Check, nullptr, actions::profileLoad,
                       -1, 64);
    }

    void update(const ViewModel &vm) override {
        const ProfileVM &p = vm.preview;

        // Neighbours (empty at the ends of the list).
        const bool hasPrevious = vm.ui.hasPrevProfile && vm.previousName[0] != '\0';
        const bool hasNext = vm.ui.hasNextProfile && vm.nextName[0] != '\0';
        setCached(previous_, previousText_, hasPrevious ? vm.previousName : "");
        setCached(next_, nextText_, hasNext ? vm.nextName : "");
        theme::setVisible(previous_, hasPrevious);
        theme::setVisible(previousHit_, hasPrevious);
        theme::setVisible(next_, hasNext);
        theme::setVisible(nextHit_, hasNext);

        setCached(name_, nameText_, p.name);
        updateCurrentMark(p.valid && vm.selected.valid && strcmp(p.id, vm.selected.id) == 0);

        // One line: newlines in the description become spaces.
        char description[sizeof(ProfileVM::description)];
        copyText(description, p.description);
        for (char *c = description; *c != '\0'; c++)
            if (*c == '\n' || *c == '\r' || *c == '\t')
                *c = ' ';
        setCached(description_, descriptionText_, description);

        updateCurve(p);
        updateFigures(p);
        updateImage(vm.previewImage);

        // The picture replaces the curve, the description and the figures (as the EEZ picker's image view did;
        // at 112 px it would collide with both lines). Until it has loaded, the curve stays.
        const bool pictureMode = p.hasImage && vm.ui.profileDetailsVisible && imageReady_;
        theme::setVisible(image_, pictureMode);
        theme::setVisible(baseline_, !pictureMode);
        theme::setVisible(curve_, !pictureMode && curveVisible_);
        theme::setVisible(description_, !pictureMode && descriptionText_[0] != '\0');
        for (int i = 0; i < FIGURE_SLOTS; i++)
            figures_[i].setVisible(!pictureMode && i < figureCount_);
        theme::setVisible(toggleHit_, p.hasImage);
    }

    void destroy() override { releaseImage(true); }

    // Spec 4.13: temperature ok with the index at the previewed profile's temperature (set once, so stepping
    // through profiles moves the index without a detour to the boiler target); pressure idle.
    void updateArcs(const ViewModel &vm, SideArcs &arcs) override {
        arcs.temperature.setMode(SideScale::Mode::Ok);
        arcs.temperature.setValue(vm.boiler.currentTemp);
        arcs.temperature.setSetpoint(vm.preview.valid ? vm.preview.temperature : vm.boiler.targetTemp);
        arcs.pressure.setMode(SideScale::Mode::Idle);
        arcs.pressure.setValue(0);
        arcs.pressure.setSetpoint(NAN);
    }

    bool swipeUpOpensMenu(const ViewModel &) const override { return true; }

    bool onSwipe(lv_dir_t dir) override {
        if (dir == LV_DIR_LEFT) {
            actions::nextProfile();
            return true;
        }
        if (dir == LV_DIR_RIGHT) {
            actions::previousProfile();
            return true;
        }
        return false;
    }

  private:
    static constexpr int FIGURE_SLOTS = 3;

    static lv_obj_t *neighbourLabel(lv_obj_t *root, lv_coord_t top) {
        lv_obj_t *label = theme::label(root, &theme::styles().figure, "", NEIGHBOUR_MAX_W);
        oneLine(label);
        lv_obj_add_style(label, const_cast<lv_style_t *>(&theme::styles().pressed), LV_STATE_PRESSED);
        theme::placeCentered(label, top);
        lv_obj_add_flag(label, LV_OBJ_FLAG_HIDDEN);
        return label;
    }

    static lv_obj_t *neighbourHit(lv_obj_t *root, lv_coord_t top, lv_obj_t *label, Action action) {
        const lv_coord_t centerY = top + lv_font_get_line_height(theme::FONT_FIGURE) / 2;
        lv_obj_t *hit = hitArea(root, ROW_X1, centerY - ROW_H / 2, ROW_X2, centerY + ROW_H / 2, action);
        lv_obj_add_event_cb(hit, mirrorPress, LV_EVENT_ALL, label);
        lv_obj_add_flag(hit, LV_OBJ_FLAG_HIDDEN);
        return hit;
    }

    // Rust marks the profile in use (the EEZ picker's "is current" state); while browsing others the reading
    // window stays, drawn in scale.
    void updateCurrentMark(bool current) {
        if (currentMarkSet_ && current == current_)
            return;
        current_ = current;
        currentMarkSet_ = true;
        const lv_color_t color = current ? theme::RUST : theme::SCALE;
        lv_obj_set_style_bg_color(tickLeft_, color, LV_PART_MAIN);
        lv_obj_set_style_bg_color(tickRight_, color, LV_PART_MAIN);
    }

    // Pressure targets over time, scaled to the plot (x: whole profile, y: 0..10 bar). Rebuilt only on change.
    void updateCurve(const ProfileVM &p) {
        const int n = LV_CLAMP(0, p.curvePoints, VM_PROFILE_CURVE_POINTS);
        if (n == curveN_ && memcmp(p.curveT, curveT_, sizeof(float) * n) == 0 &&
            memcmp(p.curveP, curveP_, sizeof(float) * n) == 0)
            return;
        curveN_ = n;
        memcpy(curveT_, p.curveT, sizeof(float) * n);
        memcpy(curveP_, p.curveP, sizeof(float) * n);

        const float total = n > 0 ? curveT_[n - 1] : 0.0f;
        curveVisible_ = n >= 2 && total > 0.0f;
        if (!curveVisible_)
            return; // update() hides the line
        const float w = static_cast<float>(CURVE_X2 - CURVE_X1);
        const float h = static_cast<float>(CURVE_BASE_Y - CURVE_Y1);
        for (int i = 0; i < n; i++) {
            const float ft = LV_CLAMP(0.0f, curveT_[i] / total, 1.0f);
            const float fp = LV_CLAMP(0.0f, curveP_[i] / CURVE_MAX_BAR, 1.0f);
            points_[i].x = static_cast<lv_coord_t>(lroundf(ft * w));
            points_[i].y = static_cast<lv_coord_t>(lroundf((CURVE_BASE_Y - CURVE_Y1) - fp * h));
        }
        lv_line_set_points(curve_, points_, static_cast<uint16_t>(n));
    }

    // "93 °C  36 g  30 s" (weight only for volumetric profiles, time only when the profile has one), 24 px apart,
    // centred as a row. Units in the label style; no separators.
    void updateFigures(const ProfileVM &p) {
        char values[FIGURE_SLOTS][12];
        const char *units[FIGURE_SLOTS] = {};
        int count = 0;
        if (p.valid) {
            fmtFigure(values[count], sizeof(values[count]), p.temperature);
            units[count++] = "\xC2\xB0" "C";
            if (p.volumetric && p.targetWeight > 0.0f) {
                fmtFigure(values[count], sizeof(values[count]), p.targetWeight);
                units[count++] = "g";
            }
            if (p.durationS > 0.0f) {
                fmtNum(values[count], sizeof(values[count]), p.durationS, 0);
                units[count++] = "s";
            }
        }
        lv_coord_t widths[FIGURE_SLOTS] = {};
        for (int i = 0; i < count; i++) {
            figures_[i].set(values[i], units[i]);
            widths[i] = figures_[i].width();
        }
        if (count == figureCount_ && memcmp(widths, figureWidths_, sizeof(widths)) == 0)
            return;
        figureCount_ = count;
        memcpy(figureWidths_, widths, sizeof(widths));
        lv_coord_t total = 0;
        for (int i = 0; i < count; i++)
            total += widths[i] + (i > 0 ? FIGURE_GAP : 0);
        lv_coord_t x = theme::CENTER - total / 2;
        for (int i = 0; i < count; i++) {
            figures_[i].setPos(x + widths[i] / 2, FIGURES_TOP);
            x += widths[i] + FIGURE_GAP;
        }
    }

    // Copies a newly loaded SD picture into our own buffer (the source pixels are freed after this render).
    void updateImage(const lv_img_dsc_t *src) {
        if (src == nullptr || src->data == nullptr) {
            sourceData_ = nullptr;
            imageReady_ = false;
            return;
        }
        if (src->data == sourceData_)
            return;
        sourceData_ = src->data;
        imageReady_ = downscale(*src);
        if (!imageReady_)
            return;
        if (!imageSrcSet_) {
            lv_img_set_src(image_, &imageDsc_);
            imageSrcSet_ = true;
        } else {
            lv_obj_invalidate(image_);
        }
    }

    // Box-filters the picture to IMAGE_D x IMAGE_D and bakes the round, anti-aliased edge against paper.
    bool downscale(const lv_img_dsc_t &src) {
#if LV_COLOR_DEPTH == 16
        const uint32_t sw = src.header.w;
        const uint32_t sh = src.header.h;
        if (src.header.cf != LV_IMG_CF_TRUE_COLOR || sw < static_cast<uint32_t>(IMAGE_D) ||
            sh < static_cast<uint32_t>(IMAGE_D) || src.data_size < sw * sh * sizeof(lv_color_t))
            return false;
        if (pixels_ == nullptr) {
            pixels_ = static_cast<lv_color_t *>(lv_mem_alloc(IMAGE_D * IMAGE_D * sizeof(lv_color_t)));
            if (pixels_ == nullptr)
                return false;
            memset(&imageDsc_, 0, sizeof(imageDsc_));
            imageDsc_.header.always_zero = 0;
            imageDsc_.header.cf = LV_IMG_CF_TRUE_COLOR;
            imageDsc_.header.w = IMAGE_D;
            imageDsc_.header.h = IMAGE_D;
            imageDsc_.data_size = IMAGE_D * IMAGE_D * sizeof(lv_color_t);
            imageDsc_.data = reinterpret_cast<const uint8_t *>(pixels_);
        }
        const auto *in = reinterpret_cast<const lv_color_t *>(src.data);
        const float radius = IMAGE_D / 2.0f;
        for (lv_coord_t dy = 0; dy < IMAGE_D; dy++) {
            const uint32_t sy0 = dy * sh / IMAGE_D;
            const uint32_t sy1 = LV_MAX(sy0 + 1, (dy + 1) * sh / IMAGE_D);
            const float fy = dy + 0.5f - radius;
            for (lv_coord_t dx = 0; dx < IMAGE_D; dx++) {
                lv_color_t &out = pixels_[dy * IMAGE_D + dx];
                const float fx = dx + 0.5f - radius;
                const float coverage = radius + 0.5f - sqrtf(fx * fx + fy * fy);
                if (coverage <= 0.0f) {
                    out = theme::PAPER;
                    continue;
                }
                const uint32_t sx0 = dx * sw / IMAGE_D;
                const uint32_t sx1 = LV_MAX(sx0 + 1, (dx + 1) * sw / IMAGE_D);
                uint32_t r = 0, g = 0, b = 0, count = 0;
                for (uint32_t sy = sy0; sy < sy1; sy++) {
                    const lv_color_t *row = in + sy * sw;
                    for (uint32_t sx = sx0; sx < sx1; sx++) {
                        r += LV_COLOR_GET_R(row[sx]);
                        g += LV_COLOR_GET_G(row[sx]);
                        b += LV_COLOR_GET_B(row[sx]);
                        count++;
                    }
                }
                lv_color_t c;
                c.full = 0;
                LV_COLOR_SET_R(c, (r + count / 2) / count);
                LV_COLOR_SET_G(c, (g + count / 2) / count);
                LV_COLOR_SET_B(c, (b + count / 2) / count);
                out = coverage >= 1.0f ? c : lv_color_mix(c, theme::PAPER, static_cast<lv_opa_t>(coverage * 255.0f));
            }
        }
        return true;
#else
        (void)src;
        return false;
#endif
    }

    void releaseImage(bool hideImage) {
        if (pixels_ == nullptr)
            return;
        if (hideImage && image_ != nullptr)
            lv_obj_add_flag(image_, LV_OBJ_FLAG_HIDDEN); // never drawn again before the tree is deleted
        lv_mem_free(pixels_);
        pixels_ = nullptr;
        imageReady_ = false;
        sourceData_ = nullptr;
    }

    lv_obj_t *previous_ = nullptr;
    lv_obj_t *name_ = nullptr;
    lv_obj_t *description_ = nullptr;
    lv_obj_t *next_ = nullptr;
    lv_obj_t *previousHit_ = nullptr;
    lv_obj_t *nextHit_ = nullptr;
    lv_obj_t *toggleHit_ = nullptr;
    lv_obj_t *tickLeft_ = nullptr;
    lv_obj_t *tickRight_ = nullptr;
    lv_obj_t *baseline_ = nullptr;
    lv_obj_t *curve_ = nullptr;
    lv_obj_t *image_ = nullptr;
    Numeral figures_[FIGURE_SLOTS];
    ActionCircle select_;

    char previousText_[sizeof(ViewModel::previousName)] = "";
    char nextText_[sizeof(ViewModel::nextName)] = "";
    char nameText_[sizeof(ProfileVM::name)] = "";
    char descriptionText_[sizeof(ProfileVM::description)] = "";

    bool current_ = false;
    bool currentMarkSet_ = false;

    int curveN_ = -1;
    float curveT_[VM_PROFILE_CURVE_POINTS] = {};
    float curveP_[VM_PROFILE_CURVE_POINTS] = {};
    lv_point_t points_[VM_PROFILE_CURVE_POINTS] = {};
    bool curveVisible_ = false;

    int figureCount_ = -1;
    lv_coord_t figureWidths_[FIGURE_SLOTS] = {};

    lv_color_t *pixels_ = nullptr;
    lv_img_dsc_t imageDsc_ = {};
    const uint8_t *sourceData_ = nullptr;
    bool imageReady_ = false;
    bool imageSrcSet_ = false;
};

} // namespace

std::unique_ptr<Screen> makeProfilesScreen() { return std::unique_ptr<Screen>(new ProfilesScreen()); }

} // namespace anita
