// Steam (spec v3.9, v3.10): a mode. The hero is the live boiler, 55 % with "↑ 135°" while it heats; at the steam
// temperature it snaps to the target with "• Ready". Steaming is the machine's knob; the glass Stop disc (owner) ends
// Steam mode: back to Brew, the boiler cooling to the shot temperature (Flush on Brew cools it faster), and the menu.
// − + change the target; a swipe up or down (the handle) goes to the menu still in Steam mode. A dual boiler keeps its
// steam heater toggle instead.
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
        readyRow_.dotItem(root, 6, SAGE, 6);
        setText(readyRow_.text(root, FONT_N18, CREAM, 8), "Ready to steam");
        readyRow_.setVisible(false);
        word_ = label(root, FONT_N22, CREAM, "Steam");
        placeBaseline(word_, CENTER, NAME_Y);
        boiler_.create(root);
        sides_.create(root, Icon::Minus, Icon::Plus, actions::steamTempLower, actions::steamTempRaise, 0.8f);
        handle(root);
    }

    void update(const ViewModel &vm) override {
        status_.update(vm);
        top_.update(vm, false, true, false); // no "Flush first" while steaming
        boiler_.update(vm);
        // owner: say it up top once the boiler is there; a message or a warning keeps the line
        const bool ready = readyNow(vm) && !top_.showing();
        readyRow_.setVisible(ready);
        if (ready)
            readyRow_.layout(CENTER, TOP_Y);
        if (!vm.system.dualBoiler)
            ctx_->disc->set(Disc::Kind::Glass, Icon::StopLine, actions::steamStop);
        else if (!vm.ui.steamActive)
            ctx_->disc->set(Disc::Kind::Solid, Icon::Play, actions::simpleProcessToggle);
        else
            ctx_->disc->set(Disc::Kind::None, Icon::None, nullptr);
    }

    void tick(const ViewModel &vm, uint32_t) override {
        status_.tick(vm, lv_tick_get());
        if (readyNow(vm) && vm.local.readyAgeMs < 700)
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
    Row readyRow_; // "• Ready to steam" on the top line
    lv_obj_t *word_ = nullptr;
    BoilerHero boiler_;
    Sides sides_;
};

} // namespace

std::unique_ptr<Screen> makeSteamScreen() { return std::make_unique<SteamScreen>(); }

} // namespace anita
