// The menu, the hub once the machine is on (spec v3.4, v3.9, v3.10, round 8, round 13): the live boiler on top at 48
// ("58° ↑ 93°", "• 92°", TempTop) with the status icons at its sides, the clock on the top line at 80 (a transient
// message takes its place), Brew, Steam and Water in hairline circles that switch the machine's mode (the current one
// marked: ring cream 90 %, fill 8 %, cream word), then only flush and settings at the bottom, 64 apart. Turning off
// is a 2 s hold anywhere (AnitaUI, round 13). A swipe opens the current mode's screen.
#include "Parts.h"

namespace anita {

using namespace theme;
using namespace parts;

namespace {

constexpr lv_coord_t ROW_Y = 436, ROW_PITCH = 64;

// A Meraki-style mode button: hairline circle d 124, glyph 34 at y - 10, word 16 at y + 30.
struct RingButton {
    lv_obj_t *obj = nullptr, *word = nullptr;
    Icon icon = Icon::None;
    bool active = false;
    bool pressed = false;

    void create(lv_obj_t *parent, lv_coord_t cx, lv_coord_t cy, Icon ic, const char *text, Action action) {
        icon = ic;
        obj = box(parent);
        lv_obj_add_flag(obj, LV_OBJ_FLAG_CLICKABLE);
        setPos(obj, cx - 62, cy - 62);
        setSize(obj, 124, 124);
        lv_obj_add_event_cb(obj, eventCb, LV_EVENT_ALL, this);
        lv_obj_add_event_cb(obj, clickCb, LV_EVENT_CLICKED, reinterpret_cast<void *>(action));
        word = label(parent, FONT_N16, LATTE, text);
        placeBaseline(word, cx, cy + 30);
    }
    void setActive(bool a) {
        if (a == active)
            return;
        active = a;
        setTextColor(word, a ? CREAM : LATTE);
        lv_obj_invalidate(obj);
    }
    static void clickCb(lv_event_t *e) {
        auto action = reinterpret_cast<Action>(lv_event_get_user_data(e));
        if (action)
            action();
    }
    static void eventCb(lv_event_t *e) {
        auto *self = static_cast<RingButton *>(lv_event_get_user_data(e));
        const lv_event_code_t code = lv_event_get_code(e);
        if (code == LV_EVENT_PRESSED || code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) {
            self->pressed = code == LV_EVENT_PRESSED;
            lv_obj_invalidate(self->obj);
            return;
        }
        if (code != LV_EVENT_DRAW_MAIN)
            return;
        lv_draw_ctx_t *ctx = lv_event_get_draw_ctx(e);
        lv_area_t c;
        lv_obj_get_coords(self->obj, &c);
        const float cx = (c.x1 + c.x2 + 1) / 2.0f, cy = (c.y1 + c.y2 + 1) / 2.0f;
        if (self->pressed)
            paintDisc(ctx, cx, cy, 62, CREAM, opa(0.12f));
        if (self->active)
            paintDisc(ctx, cx, cy, 62, CREAM, opa(0.08f));
        paintRing(ctx, cx, cy, 61.25f, 1.5f, CREAM, opa(self->active ? 0.9f : 0.4f));
        paintIcon(ctx, self->icon, cx, cy - 10, 34, 1.6f, CREAM, opa(self->active ? 1.0f : 0.8f));
    }
};

class MenuScreen : public Screen {
  public:
    void create(lv_obj_t *root, const ViewModel &vm) override {
        status_.create(root, false);
        temp_.create(root, TempTop::Kind::Full);
        top_.create(root);
        clock_ = label(root, FONT_N18, LATTE);
        setOpa(clock_, opa(0.85f));
        brew_.create(root, 240, 172, Icon::CupTop, "Brew", actions::modeBrew);
        steam_.create(root, 168, 298, Icon::Jug, "Steam", actions::modeSteam);
        water_.create(root, 312, 298, Icon::Water, "Water", actions::modeWater);
        // round 13: only flush and settings at the bottom, 64 apart (and Grind between them when a grinder is set up,
        // its only way in); turning off is a hold anywhere (AnitaUI)
        const bool grind = vm.system.grindAvailable;
        const Icon icons[3] = {Icon::Flush, Icon::Grind, Icon::Gear};
        const Action acts[3] = {actions::flushFromMenu, actions::grindScreen, actions::settingsScreen};
        const int n = grind ? 3 : 2;
        for (int j = 0, i = 0; j < 3; j++) {
            if (j == 1 && !grind)
                continue;
            const lv_coord_t x = CENTER - (n - 1) * ROW_PITCH / 2 + i++ * ROW_PITCH;
            hit(root, x - 30, ROW_Y - 30, 60, 60, acts[j], LV_RADIUS_CIRCLE);
            placeIcon(iconObj(root, icons[j], 25, LATTE, 1.6f), x, ROW_Y);
        }
    }

    void update(const ViewModel &vm) override {
        status_.update(vm, temp_.update(vm));
        // the clock on the top line; a transient message takes its place while it shows
        top_.update(vm, false, false);
        setVisible(clock_, !top_.showing() && vm.system.time[0] != '\0');
        setText(clock_, vm.system.time);
        placeBaseline(clock_, CENTER, TOP_Y);
        brew_.setActive(vm.system.mode == 1);
        steam_.setActive(vm.system.mode == 2 || (vm.system.dualBoiler && vm.ui.steamActive));
        water_.setActive(vm.system.mode == 3);
        ctx_->disc->set(Disc::Kind::None, Icon::None, nullptr);
    }

    void tick(const ViewModel &vm, uint32_t) override { status_.tick(vm, lv_tick_get()); }

    bool onSwipe(lv_dir_t dir) override {
        if (dir == LV_DIR_TOP || dir == LV_DIR_BOTTOM) {
            actions::openModeScreen();
            return true;
        }
        return false;
    }

  private:
    StatusRow status_;
    TempTop temp_;
    TopLine top_;
    lv_obj_t *clock_ = nullptr;
    RingButton brew_, steam_, water_;
};

} // namespace

std::unique_ptr<Screen> makeMenuScreen() { return std::make_unique<MenuScreen>(); }

} // namespace anita
