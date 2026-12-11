// The menu, the hub once the machine is on (spec v3.4, v3.9, v3.10, round 8): the status row, the boiler line at 80
// ("58° ↑ 93°", "• Ready", "• Steam ready"), Brew, Steam and Water in hairline circles that switch the machine's
// mode (the current one marked: ring cream 90 %, fill 8 %, cream word), the clock at 398, then flush, (grind), info,
// settings and power. Power needs a long press (900 ms) with a thin ring drawing round it; a short tap says "Hold to turn
// off". A swipe opens the current mode's screen.
#include "Parts.h"

namespace anita {

using namespace theme;
using namespace parts;

namespace {

constexpr uint32_t HOLD_MS = 900;
constexpr lv_coord_t ROW_Y = 436;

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
        top_.create(root);
        ready_.create(root, FONT_N18, TOP_Y);
        rise_.create(root, FONT_N18, TOP_Y);
        bare_ = label(root, FONT_N18, LATTE);
        placeBaseline(bare_, CENTER, TOP_Y);
        brew_.create(root, 240, 172, Icon::CupTop, "Brew", actions::modeBrew);
        steam_.create(root, 168, 298, Icon::Jug, "Steam", actions::modeSteam);
        water_.create(root, 312, 298, Icon::Water, "Water", actions::modeWater);
        clock_ = label(root, FONT_N18, LATTE);
        setOpa(clock_, opa(0.85f));
        // bottom row: flush, (grind), info, settings, power
        const bool grind = vm.system.grindAvailable;
        const int n = grind ? 5 : 4;
        // five glyphs sit closer together so the last one stays inside the panel's round edge
        const lv_coord_t pitch = grind ? 54 : 64;
        const lv_coord_t x0 = CENTER - (n - 1) * pitch / 2;
        int i = 0;
        auto glyph = [&](Icon ic, Action a) {
            const lv_coord_t x = x0 + pitch * i++;
            hit(root, x - 30, ROW_Y - 30, 60, 60, a, LV_RADIUS_CIRCLE);
            lv_obj_t *g = iconObj(root, ic, 25, LATTE, 1.6f);
            placeIcon(g, x, ROW_Y);
            return x;
        };
        glyph(Icon::Flush, actions::flushFromMenu);
        if (grind)
            glyph(Icon::Grind, actions::grindScreen);
        glyph(Icon::Info, actions::infoScreen);
        glyph(Icon::Gear, actions::settingsScreen);
        powerX_ = x0 + pitch * i;
        lv_obj_t *p = box(root);
        lv_obj_add_flag(p, LV_OBJ_FLAG_CLICKABLE);
        setPos(p, powerX_ - 30, ROW_Y - 30);
        setSize(p, 60, 60);
        lv_obj_set_style_radius(p, LV_RADIUS_CIRCLE, LV_PART_MAIN);
        lv_obj_set_style_bg_color(p, CREAM, LV_PART_MAIN | LV_STATE_PRESSED);
        lv_obj_set_style_bg_opa(p, opa(0.14f), LV_PART_MAIN | LV_STATE_PRESSED);
        markHitArea(p);
        lv_obj_add_event_cb(p, powerCb, LV_EVENT_ALL, this);
        lv_obj_t *g = iconObj(root, Icon::Power, 25, LATTE, 1.6f);
        placeIcon(g, powerX_, ROW_Y);
        ring_ = box(root);
        setPos(ring_, powerX_ - 26, ROW_Y - 26);
        setSize(ring_, 52, 52);
        lv_obj_add_event_cb(ring_, ringCb, LV_EVENT_DRAW_MAIN, this);
    }

    void update(const ViewModel &vm) override {
        status_.update(vm);
        const bool msg = vm.local.message[0] != '\0';
        top_.update(vm, false, false);
        const bool on = heaterOn(vm);
        const bool ready = readyNow(vm);
        ready_.setVisible(!msg && on && ready);
        rise_.setVisible(!msg && on && !ready);
        setVisible(bare_, !msg && !on);
        if (!msg && on && ready)
            ready_.update(vm.system.mode == 2 ? "Steam ready" : vm.system.mode == 3 ? "Water ready" : "Ready");
        if (!msg && on && !ready)
            rise_.update(vm.boiler.currentTemp, setTarget(vm), warming(vm));
        if (!msg && !on) {
            char b[12];
            setTextFmt(bare_, "%s\xC2\xB0", deg(b, sizeof b, vm.boiler.currentTemp));
        }
        brew_.setActive(vm.system.mode == 1);
        steam_.setActive(vm.system.mode == 2 || (vm.system.dualBoiler && vm.ui.steamActive));
        water_.setActive(vm.system.mode == 3);
        setText(clock_, vm.system.time);
        placeBaseline(clock_, CENTER, 398);
        ctx_->disc->set(Disc::Kind::None, Icon::None, nullptr);
    }

    void tick(const ViewModel &vm, uint32_t dtMs) override {
        status_.tick(vm, lv_tick_get());
        if (holdAt_ != 0) {
            const float k = fminf(1, (lv_tick_get() - holdAt_) / static_cast<float>(HOLD_MS));
            if (fabsf(k - holdK_) > 0.01f) {
                holdK_ = k;
                lv_obj_invalidate(ring_);
            }
            if (k >= 1) {
                holdAt_ = 0;
                holdK_ = 0;
                actions::powerOff();
            }
        }
        (void)dtMs;
    }

    bool onSwipe(lv_dir_t dir) override {
        if (dir == LV_DIR_TOP || dir == LV_DIR_BOTTOM) {
            actions::openModeScreen();
            return true;
        }
        return false;
    }

  private:
    static void powerCb(lv_event_t *e) {
        auto *self = static_cast<MenuScreen *>(lv_event_get_user_data(e));
        switch (lv_event_get_code(e)) {
        case LV_EVENT_PRESSED:
            self->holdAt_ = lv_tick_get();
            if (self->holdAt_ == 0)
                self->holdAt_ = 1;
            break;
        case LV_EVENT_RELEASED:
        case LV_EVENT_PRESS_LOST: {
            const uint32_t held = self->holdAt_ ? lv_tick_get() - self->holdAt_ : 0;
            const bool wasHolding = self->holdAt_ != 0;
            self->holdAt_ = 0;
            self->holdK_ = 0;
            lv_obj_invalidate(self->ring_);
            if (wasHolding && held < 250 && lv_event_get_code(e) == LV_EVENT_RELEASED)
                actions::powerHoldHint(); // let go too early after that: nothing happens
            break;
        }
        default:
            break;
        }
    }
    static void ringCb(lv_event_t *e) {
        auto *self = static_cast<MenuScreen *>(lv_event_get_user_data(e));
        if (self->holdK_ <= 0.02f)
            return;
        paintArc(lv_event_get_draw_ctx(e), self->powerX_, ROW_Y, 22, 2, -90, -90 + 360 * self->holdK_, CREAM, LV_OPA_COVER, true);
    }

    StatusRow status_;
    TopLine top_;
    ReadyWord ready_;
    RiseLine rise_;
    lv_obj_t *bare_ = nullptr, *clock_ = nullptr, *ring_ = nullptr;
    RingButton brew_, steam_, water_;
    lv_coord_t powerX_ = 0;
    uint32_t holdAt_ = 0;
    float holdK_ = 0;
};

} // namespace

std::unique_ptr<Screen> makeMenuScreen() { return std::make_unique<MenuScreen>(); }

} // namespace anita
