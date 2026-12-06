// Hot water (spec v3.9, round 9): a mode, the same grammar as Steam. The disc is glass with a dimmed play until the
// boiler is at least at the water temperature, then solid play; while pouring the hero is the time ("0:12") with the
// target under it and the disc is the glass Stop. − + change the target when idle.
#include "Parts.h"

namespace anita {

using namespace theme;
using namespace parts;

namespace {

class WaterScreen : public Screen {
  public:
    void create(lv_obj_t *root, const ViewModel &) override {
        status_.create(root, false);
        top_.create(root);
        word_ = label(root, FONT_N22, CREAM, "Water");
        placeBaseline(word_, CENTER, NAME_Y);
        boiler_.create(root);
        timer_.create(root);
        setLine_ = label(root, FONT_N20, LATTE);
        sides_.create(root, Icon::Minus, Icon::Plus, actions::steamTempLower, actions::steamTempRaise, 0.8f);
        handle(root, actions::menu);
    }

    void update(const ViewModel &vm) override {
        status_.update(vm);
        top_.update(vm, false);
        const bool pouring = vm.ui.active;
        if (pouring && pourAt_ == 0)
            pourAt_ = lv_tick_get();
        if (!pouring)
            pourAt_ = 0;
        boiler_.setVisible(!pouring);
        timer_.setVisible(pouring);
        setVisible(setLine_, pouring);
        sides_.setVisible(!pouring);
        char buf[16];
        if (pouring) {
            const uint32_t s = (lv_tick_get() - pourAt_) / 1000;
            snprintf(buf, sizeof buf, "%u:%02u", static_cast<unsigned>(s / 60), static_cast<unsigned>(s % 60));
            timer_.set(buf, Hero::Suffix::None);
            setTextFmt(setLine_, "%s\xC2\xB0", deg(buf, sizeof buf, setTarget(vm)));
            placeBaseline(setLine_, CENTER, LINE_Y);
            ctx_->disc->set(Disc::Kind::Glass, Icon::StopLine, actions::simpleProcessToggle);
            return;
        }
        boiler_.update(vm);
        // hotter is fine: pouring cools it
        if (warming(vm))
            ctx_->disc->set(Disc::Kind::Glass, Icon::Play, actions::hint, true);
        else
            ctx_->disc->set(Disc::Kind::Solid, Icon::Play, actions::simpleProcessToggle);
    }

    void tick(const ViewModel &vm, uint32_t) override {
        status_.tick(vm, lv_tick_get());
        if (vm.ui.active || (readyNow(vm) && vm.local.readyAgeMs < 700))
            update(vm);
    }

    bool onSwipe(lv_dir_t dir) override {
        if (dir == LV_DIR_TOP || dir == LV_DIR_BOTTOM)
            actions::menu();
        return true;
    }

  private:
    StatusRow status_;
    TopLine top_;
    lv_obj_t *word_ = nullptr, *setLine_ = nullptr;
    BoilerHero boiler_;
    Hero timer_;
    Sides sides_;
    uint32_t pourAt_ = 0;
};

} // namespace

std::unique_ptr<Screen> makeWaterScreen() { return std::make_unique<WaterScreen>(); }

} // namespace anita
