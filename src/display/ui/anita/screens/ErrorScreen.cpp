// Problems (spec v3.2, v3.3): one glyph, one line. Too hot: the boiler on the hero with "Too hot" and a glass ↻ at
// 55 % until it is below 100°, then solid. Sensor: "Check the temperature sensor", solid ↻. The controller link:
// "Connecting" with a turning arc, after 60 s "Check the cable" and solid ↻. Version mismatch: "Update the
// controller", both versions, solid (i).
#include "Parts.h"

namespace anita {

using namespace theme;
using namespace parts;

namespace {

constexpr int ERR_RUNAWAY = 4;            // ERROR_CODE_RUNAWAY
constexpr uint32_t LINK_LONG_MS = 60000;

class ErrorScreen : public Screen {
  public:
    void create(lv_obj_t *root, const ViewModel &) override {
        alertSmall_ = iconObj(root, Icon::Alert, 28, HONEY, 1.7f);
        placeIcon(alertSmall_, CENTER, TOP_Y + 40);
        alertBig_ = iconObj(root, Icon::Alert, 40, HONEY, 1.6f);
        placeIcon(alertBig_, CENTER, 200);
        hero_.create(root);
        line_ = label(root, FONT_N20, HONEY);
        title_ = label(root, FONT_N22, CREAM, "", 360);
        sub_ = label(root, FONT_N18, LATTE);
        link_ = label(root, FONT_N20, LATTE, "Connecting");
        spinner_ = box(root);
        setPos(spinner_, CENTER - 36, 218 - 36);
        setSize(spinner_, 72, 72);
        lv_obj_add_event_cb(spinner_, spinnerCb, LV_EVENT_DRAW_MAIN, this);
        since_ = lv_tick_get();
    }

    void update(const ViewModel &vm) override {
        const SystemVM &s = vm.system;
        const float T = vm.boiler.currentTemp;
        enum { HOT, SENSOR, LINK, CABLE, MISMATCH } kind;
        if (s.state == SystemState::ProtocolMismatch)
            kind = MISMATCH;
        else if (s.errorCode == ERR_RUNAWAY)
            kind = (T > 0 && T < 250) ? HOT : SENSOR;
        else if (s.state == SystemState::WaitingController || s.errorCode == 0)
            kind = lv_tick_get() - since_ < LINK_LONG_MS ? LINK : CABLE;
        else
            kind = CABLE;
        for (lv_obj_t *o : {alertSmall_, alertBig_, line_, title_, sub_, link_, spinner_})
            setVisible(o, false);
        hero_.setVisible(false);
        char buf[48];
        switch (kind) {
        case HOT: {
            const bool ok = T < 100;
            setVisible(alertSmall_, true);
            hero_.setVisible(true);
            hero_.set(deg(buf, sizeof buf, T), Hero::Suffix::Degree);
            hero_.setOpa(1);
            setVisible(line_, true);
            setText(line_, ok ? "Cool enough" : "Too hot");
            setTextColor(line_, ok ? LATTE : HONEY);
            placeBaseline(line_, CENTER, LINE_Y);
            if (ok)
                ctx_->disc->set(Disc::Kind::Solid, Icon::Restart, actions::restart);
            else
                ctx_->disc->set(Disc::Kind::Glass, Icon::Restart, nullptr, true);
            break;
        }
        case LINK:
            setVisible(spinner_, true);
            setVisible(link_, true);
            placeBaseline(link_, CENTER, LINE_Y - 8);
            ctx_->disc->set(Disc::Kind::None, Icon::None, nullptr);
            break;
        case SENSOR:
        case CABLE:
        case MISMATCH:
            setVisible(alertBig_, true);
            setVisible(title_, true);
            setText(title_, kind == SENSOR ? "Check the temperature sensor" : kind == CABLE ? "Check the cable" : "Update the controller");
            placeBaseline(title_, CENTER, LINE_Y - 26);
            if (kind == MISMATCH) {
                setVisible(sub_, true);
                snprintf(buf, sizeof buf, "%s and %s", s.displayVersion, s.controllerVersion);
                setText(sub_, buf);
                placeBaseline(sub_, CENTER, LINE_Y + 4);
                ctx_->disc->set(Disc::Kind::Solid, Icon::Info, actions::infoScreen);
            } else {
                ctx_->disc->set(Disc::Kind::Solid, Icon::Restart, actions::restart);
            }
            break;
        }
        linkShown_ = kind == LINK;
    }

    void tick(const ViewModel &vm, uint32_t) override {
        if (linkShown_) {
            lv_obj_invalidate(spinner_);
            if (lv_tick_get() - since_ >= LINK_LONG_MS)
                update(vm);
        }
    }

  private:
    static void spinnerCb(lv_event_t *e) {
        const float a = (lv_tick_get() % 1500) / 1500.0f * 360;
        paintArc(lv_event_get_draw_ctx(e), CENTER, 218, 30, 2, a, a + 80, CREAM, LV_OPA_COVER, true);
    }

    lv_obj_t *alertSmall_ = nullptr, *alertBig_ = nullptr, *line_ = nullptr, *title_ = nullptr, *sub_ = nullptr,
             *link_ = nullptr, *spinner_ = nullptr;
    Hero hero_;
    uint32_t since_ = 0;
    bool linkShown_ = false;
};

} // namespace

std::unique_ptr<Screen> makeErrorScreen() { return std::make_unique<ErrorScreen>(); }

} // namespace anita
