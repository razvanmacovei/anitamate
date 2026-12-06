// Steam (spec v3.9, v3.10): a mode. The hero is the live boiler, 55 % with "↑ 135°" while it heats; at the steam
// temperature it snaps to the target with "• Ready" and the disc goes away (steaming is the machine's knob). − + change
// the target; the handle goes back to the menu, still in Steam mode. A dual boiler keeps its steam heater toggle.
#include "Parts.h"

namespace anita {

using namespace theme;
using namespace parts;

namespace {

class SteamScreen : public Screen {
  public:
    void create(lv_obj_t *root, const ViewModel &) override {
        status_.create(root, false);
        top_.create(root);
        word_ = label(root, FONT_N22, CREAM, "Steam");
        placeBaseline(word_, CENTER, NAME_Y);
        boiler_.create(root);
        sides_.create(root, Icon::Minus, Icon::Plus, actions::steamTempLower, actions::steamTempRaise, 0.8f);
        handle(root, actions::menu);
    }

    void update(const ViewModel &vm) override {
        status_.update(vm);
        top_.update(vm, false);
        boiler_.update(vm);
        if (vm.system.dualBoiler && !vm.ui.steamActive)
            ctx_->disc->set(Disc::Kind::Solid, Icon::Play, actions::simpleProcessToggle);
        else if (readyNow(vm))
            ctx_->disc->set(Disc::Kind::None, Icon::None, nullptr);
        else
            ctx_->disc->set(Disc::Kind::Glass, Icon::None, actions::hint);
    }

    void tick(const ViewModel &vm, uint32_t) override {
        status_.tick(vm, lv_tick_get());
        if (readyNow(vm) && vm.local.readyAgeMs < 700)
            boiler_.update(vm);
    }

    bool onSwipe(lv_dir_t dir) override {
        if (dir == LV_DIR_TOP || dir == LV_DIR_BOTTOM)
            actions::menu();
        return true;
    }

  private:
    StatusRow status_;
    TopLine top_;
    lv_obj_t *word_ = nullptr;
    BoilerHero boiler_;
    Sides sides_;
};

} // namespace

std::unique_ptr<Screen> makeSteamScreen() { return std::make_unique<SteamScreen>(); }

} // namespace anita
