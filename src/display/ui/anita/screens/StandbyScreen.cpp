// Standby (spec v3.3, v3.10, round 8/9): the machine is off. Asleep, the always-on clock: Fraunces 120 cream at 42 % (the awake size)
// on a black ground, the date under it, redrawn when the minute changes, shifted by at most 4 px every
// 3 minutes, nothing else (with "Standby display" off the backlight is off). A touch wakes it: the clock at 120 and
// full cream, the date at 75 %, the status row (acting in place only) and the glass power disc; 8 s untouched it
// falls asleep again. Also shows the software update and heater tuning progress.
#include "../widgets/Disc.h"
#include "Parts.h"

namespace anita {

using namespace theme;
using namespace parts;

namespace {

constexpr int8_t AOD_SHIFT[8][2] = {{0, 0}, {3, -2}, {-2, 3}, {-3, -2}, {2, 3}, {4, 0}, {-4, 1}, {1, -4}};

// A translucent capsule with the percentage (update, tuning), spec v3.3.
class ProgressPill {
  public:
    void create(lv_obj_t *parent) {
        track_ = box(parent);
        setPos(track_, 90, 232 - 38);
        setSize(track_, 300, 76);
        lv_obj_set_style_radius(track_, 38, 0);
        lv_obj_set_style_bg_color(track_, CREAM, 0);
        lv_obj_set_style_bg_opa(track_, opa(0.10f), 0);
        fill_ = box(parent);
        setPos(fill_, 90, 232 - 38);
        setSize(fill_, 76, 76);
        lv_obj_set_style_radius(fill_, 38, 0);
        lv_obj_set_style_bg_color(fill_, CREAM, 0);
        lv_obj_set_style_bg_opa(fill_, opa(0.22f), 0);
        pct_ = label(parent, FONT_PERCENT, CREAM);
    }
    void set(float p, bool known) {
        const lv_coord_t w = static_cast<lv_coord_t>(fmaxf(76, 300 * fminf(1, fmaxf(0, p))));
        if (lv_obj_get_width(fill_) != w)
            setWidth(fill_, w);
        setVisible(fill_, known);
        setVisible(pct_, known);
        setTextFmt(pct_, "%d%%", static_cast<int>(lroundf(p * 100)));
        placeBaseline(pct_, CENTER, 232 + 13);
    }
    void show(bool v) {
        setVisible(track_, v);
        setVisible(fill_, v);
        setVisible(pct_, v);
    }

  private:
    lv_obj_t *track_ = nullptr, *fill_ = nullptr, *pct_ = nullptr;
};

class StandbyScreen : public Screen {
  public:
    void create(lv_obj_t *root, const ViewModel &) override {
        status_.create(root, true);
        clockBig_.create(root, FONT_HERO);
        clockSmall_.create(root, FONT_CLOCK);
        brand_ = label(root, FONT_BRAND, CREAM, "AnitaMate");
        date_ = label(root, FONT_N18, LATTE);
        title_ = label(root, FONT_N20, LATTE);
        placeBaseline(title_, CENTER, NAME_Y);
        pill_.create(root);
    }

    void update(const ViewModel &vm) override {
        const SystemState st = vm.system.state;
        const bool updating = st == SystemState::Updating || vm.system.otaProgress >= 0;
        const bool tuning = st == SystemState::Autotuning;
        if (updating || tuning) {
            status_.setOpa(0);
            status_.update(vm);
            clockBig_.setVisible(false);
            clockSmall_.setVisible(false);
            setVisible(brand_, false);
            setVisible(date_, false);
            setVisible(title_, true);
            setText(title_, updating ? "Software update" : "Tuning the heater");
            pill_.show(true);
            pill_.set(updating ? fmaxf(0, vm.system.otaProgress) / 100.0f : 0, updating);
            ctx_->disc->set(Disc::Kind::None, Icon::None, nullptr);
            return;
        }
        setVisible(title_, false);
        pill_.show(false);
        const bool awake = vm.local.awake;
        const int8_t *shift = AOD_SHIFT[awake ? 0 : (lv_tick_get() / 180000) % 8];
        const lv_coord_t dx = shift[0], dy = shift[1];
        status_.setOpa(awake ? 1 : 0);
        status_.update(vm);
        const bool hasTime = vm.system.time[0] != '\0';
        clockBig_.setVisible(hasTime); // asleep the same size as awake (round 12), only dimmer
        clockSmall_.setVisible(false);
        setVisible(brand_, !hasTime);
        if (hasTime) {
            Hero &c = clockBig_;
            c.set(vm.system.time, Hero::Suffix::None);
            c.place(CENTER + dx, HERO_Y + dy);
            c.setOpa(awake ? 1.0f : 0.42f);
        } else {
            placeBaseline(brand_, CENTER + dx, HERO_Y - 30 + dy);
            setOpa(brand_, opa(awake ? 1.0f : 0.42f));
        }
        setText(date_, vm.system.date);
        setOpa(date_, opa(awake ? 0.75f : 0.30f));
        placeBaseline(date_, CENTER + dx, LINE_Y + dy);
        if (awake)
            ctx_->disc->set(Disc::Kind::Glass, Icon::Power, actions::powerOn);
        else
            ctx_->disc->set(Disc::Kind::None, Icon::None, nullptr);
    }

    void tick(const ViewModel &vm, uint32_t) override {
        if (vm.local.awake)
            status_.tick(vm, lv_tick_get());
    }

    void onBackgroundTap() override { actions::wake(); }
    bool onSwipe(lv_dir_t) override {
        actions::wake();
        return true;
    }

  private:
    StatusRow status_;
    Hero clockBig_, clockSmall_;
    lv_obj_t *brand_ = nullptr, *date_ = nullptr, *title_ = nullptr;
    ProgressPill pill_;
};

} // namespace

std::unique_ptr<Screen> makeStandbyScreen() { return std::make_unique<StandbyScreen>(); }

} // namespace anita
