// Grind (spec v3.3; only with a grinder): "Grind", the target (or the weight while grinding) with its unit, Weight
// and Time as bare words, − + when idle, solid play or the glass Stop, the handle; a swipe up or down
// goes back to the menu (round 13: the handle is only a sign).
#include "Parts.h"

namespace anita {

using namespace theme;
using namespace parts;

namespace {

class GrindScreen : public Screen {
  public:
    void create(lv_obj_t *root, const ViewModel &) override {
        status_.create(root, false);
        word_ = label(root, FONT_N22, CREAM, "Grind");
        placeBaseline(word_, CENTER, NAME_Y);
        hero_.create(root);
        byWeight_ = label(root, FONT_N18, LATTE, "Weight");
        byTime_ = label(root, FONT_N18, LATTE, "Time");
        const lv_coord_t ww = textWidth(FONT_N18, "Weight"), wt = textWidth(FONT_N18, "Time"), gap = 22;
        const lv_coord_t x0 = CENTER - (ww + wt + gap) / 2;
        placeBaselineLeft(byWeight_, x0, LINE_Y);
        placeBaselineLeft(byTime_, x0 + ww + gap, LINE_Y);
        hit(root, x0 - gap / 2, LINE_Y - 30, ww + gap, 48, [] { actions::grindMode(true); }, 20);
        hit(root, x0 + ww + gap / 2, LINE_Y - 30, wt + gap, 48, [] { actions::grindMode(false); }, 20);
        sides_.create(root, Icon::Minus, Icon::Plus, actions::grindTargetLower, actions::grindTargetRaise, 1);
        handle(root);
    }

    void update(const ViewModel &vm) override {
        status_.update(vm);
        const bool wm = vm.ui.grindVolumetric, on = vm.ui.grindActive;
        char buf[16];
        if (on && wm)
            snprintf(buf, sizeof buf, "%.1f", static_cast<double>(vm.scale.weight));
        else if (wm)
            snprintf(buf, sizeof buf, "%.1f", static_cast<double>(vm.grind.targetWeight));
        else
            snprintf(buf, sizeof buf, "%.1f", vm.grind.targetTimeMs / 1000.0);
        hero_.set(buf, Hero::Suffix::Unit, wm ? "g" : "s");
        setOpa(byWeight_, opa(wm ? 1 : 0.45f));
        setOpa(byTime_, opa(wm ? 0.45f : 1));
        sides_.setVisible(!on);
        ctx_->disc->set(on ? Disc::Kind::Glass : Disc::Kind::Solid, on ? Icon::StopLine : Icon::Play, actions::grindToggle);
    }

    void tick(const ViewModel &vm, uint32_t) override { status_.tick(vm, lv_tick_get()); }

    bool onSwipe(lv_dir_t dir) override {
        if (dir == LV_DIR_TOP || dir == LV_DIR_BOTTOM)
            actions::menu();
        return true;
    }

  private:
    StatusRow status_;
    lv_obj_t *word_ = nullptr, *byWeight_ = nullptr, *byTime_ = nullptr;
    Hero hero_;
    Sides sides_;
};

} // namespace

std::unique_ptr<Screen> makeGrindScreen() { return std::make_unique<GrindScreen>(); }

} // namespace anita
