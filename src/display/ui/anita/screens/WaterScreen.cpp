// Hot water (spec v3.9, round 9): a mode, the same grammar as Steam. The disc is glass with a dimmed play until the
// boiler is at least at the water temperature, then solid play; the disc is the glass Stop while the pump runs.
// − + change the target when idle.
// Round 13: on the Anita the water leaves through the steam wand, so after ▶ the owner opens the knob by hand. While
// the pump runs the hero is the millilitres poured, from the pump's estimated flow, counted only while water really
// flows (over 0.5 ml/s: against the closed knob the pressure climbs and the model's flow falls to about 0). Until then
// the line says "Open the knob" in honey; after it, "88° ↑ 90°" (live, arrow, target) or "• 90°" at the target.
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
        setLine_ = label(root, FONT_N20, HONEY, "Open the knob");
        rise_.create(root, FONT_N20, LINE_Y);
        ready_.create(root, FONT_N20, LINE_Y);
        sides_.create(root, Icon::Minus, Icon::Plus, actions::steamTempLower, actions::steamTempRaise, 0.8f);
        handle(root);
    }

    void update(const ViewModel &vm) override {
        status_.update(vm);
        top_.update(vm, false, true, false); // no "Flush first" for hot water
        const bool pouring = vm.ui.active;
        if (!pouring)
            ml_ = 0;
        boiler_.setVisible(!pouring);
        timer_.setVisible(pouring);
        sides_.setVisible(!pouring);
        const bool flowing = pouring && ml_ >= 0.5f;
        setVisible(setLine_, pouring && !flowing);
        const bool atTarget = fabsf(vm.boiler.currentTemp - setTarget(vm)) < READY_BAND;
        rise_.setVisible(flowing && !atTarget);
        ready_.setVisible(flowing && atTarget);
        char buf[16];
        if (pouring) {
            snprintf(buf, sizeof buf, "%d", static_cast<int>(ml_));
            timer_.set(buf, Hero::Suffix::Unit, "ml");
            placeBaseline(setLine_, CENTER, LINE_Y);
            if (flowing && !atTarget)
                rise_.update(vm.boiler.currentTemp, setTarget(vm), vm.boiler.currentTemp < setTarget(vm));
            if (flowing && atTarget) {
                char t[16];
                snprintf(t, sizeof t, "%s\xC2\xB0", deg(buf, sizeof buf, vm.boiler.currentTemp));
                ready_.update(t);
            }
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

    void tick(const ViewModel &vm, uint32_t dtMs) override {
        status_.tick(vm, lv_tick_get());
        if (vm.ui.active && vm.boiler.currentFlow > 0.5f) // the estimate, only while water really flows
            ml_ += vm.boiler.currentFlow * dtMs / 1000.0f;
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
    RiseLine rise_;
    ReadyWord ready_;
    Sides sides_;
    float ml_ = 0;
};

} // namespace

std::unique_ptr<Screen> makeWaterScreen() { return std::make_unique<WaterScreen>(); }

} // namespace anita
