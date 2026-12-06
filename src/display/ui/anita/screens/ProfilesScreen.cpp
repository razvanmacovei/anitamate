// The profile picker (round 9): no art, just the name in the middle (Nunito 30 at 224) and "30 s  |  36 g" under it,
// ‹ › at 80 %, the solid check uses the profile. A swipe left or right steps, up or down goes back.
#include "Parts.h"

namespace anita {

using namespace theme;
using namespace parts;

namespace {

class ProfilesScreen : public Screen {
  public:
    void create(lv_obj_t *root, const ViewModel &) override {
        name_ = label(root, FONT_N30, CREAM, "", 300);
        spec_ = label(root, FONT_N20, LATTE);
        sides_.create(root, Icon::ChevronLeft, Icon::ChevronRight, actions::pickerPrevious, actions::pickerNext, 0.8f);
    }

    void update(const ViewModel &vm) override {
        const ProfileVM &p = vm.preview;
        setText(name_, p.valid ? p.name : "");
        placeBaseline(name_, CENTER, NAME_Y + 72);
        char buf[32];
        if (p.volumetric && p.targetWeight > 0)
            snprintf(buf, sizeof buf, "%d s  |  %d g", static_cast<int>(lroundf(p.durationS)), static_cast<int>(lroundf(p.targetWeight)));
        else
            snprintf(buf, sizeof buf, "%d s", static_cast<int>(lroundf(p.durationS)));
        setText(spec_, buf);
        placeBaseline(spec_, CENTER, NAME_Y + 112);
        sides_.setVisible(vm.ui.hasNextProfile);
        ctx_->disc->set(Disc::Kind::Solid, Icon::Check, actions::profileLoad);
    }

    bool onSwipe(lv_dir_t dir) override {
        if (dir == LV_DIR_LEFT)
            actions::pickerNext();
        else if (dir == LV_DIR_RIGHT)
            actions::pickerPrevious();
        else
            actions::profilesBack();
        return true;
    }

  private:
    lv_obj_t *name_ = nullptr, *spec_ = nullptr;
    Sides sides_;
};

} // namespace

std::unique_ptr<Screen> makeProfilesScreen() { return std::make_unique<ProfilesScreen>(); }

} // namespace anita
