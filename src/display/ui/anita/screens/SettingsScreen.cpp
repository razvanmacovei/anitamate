// Settings (round 12): the screen's own settings, one per page. The name (Nunito 20, latte) at 176, the value
// (Nunito 30, cream) at 240; number pages get − + at x 150 and 330, toggle pages flip on a tap of the value ("Tap to
// change" under it). Page dots at 318, ‹ › and a swipe left or right step the pages (wrapping), a swipe up or
// down (the handle, round 13 only a sign) goes back to the menu. Changes apply at once and are saved like the web app's.
// Round 13: the last page, "Web app", is the QR code that was Info's (name at 146, the code 136 px centred at 236,
// the dots at 324); its - + and tap do nothing.
#include "Parts.h"

#include <cstring>

namespace anita {

lv_obj_t *groundQr(lv_obj_t *parent, lv_coord_t size, lv_color_t color); // InfoScreen.cpp

using namespace theme;
using namespace parts;
using actions::Setting;

namespace {

constexpr int PAGES = static_cast<int>(Setting::Count);
constexpr lv_coord_t NAME_BASE = 176, VALUE_BASE = 240, HINT_BASE = 278, ROW_Y = 228, DOTS_Y = 318;
constexpr lv_coord_t MINUS_X = 150, PLUS_X = 330;
// the Web app page: the name higher, the code (136 px with its quiet zone) centred at 236, the dots lower
constexpr lv_coord_t QR_NAME_BASE = 146, QR_Y = 236, QR_SIZE = 122, QR_DOTS_Y = 324;

const char *const NAMES[PAGES] = {"Screen", "Brightness", "Always-on clock", "Clock", "Turn off after", "Web app"};

int g_firstPage = 0;

bool isToggle(Setting s) { return s == Setting::Rotation || s == Setting::AlwaysOn || s == Setting::Clock; }

class SettingsScreen : public Screen {
  public:
    SettingsScreen() : page_(g_firstPage) { self_ = this; }
    ~SettingsScreen() override {
        if (self_ == this)
            self_ = nullptr;
    }

    void create(lv_obj_t *root, const ViewModel &) override {
        name_ = label(root, FONT_N20, LATTE);
        value_ = label(root, FONT_N30, CREAM);
        hint_ = label(root, FONT_N16, LATTE, "Tap to change");
        setOpa(hint_, opa(0.7f));
        placeBaseline(hint_, CENTER, HINT_BASE);
        tapHit_ = hit(root, CENTER - 120, ROW_Y - 40, 240, 80, onTap, 40);
        minusHit_ = hit(root, MINUS_X - 32, ROW_Y - 32, 64, 64, onMinus, LV_RADIUS_CIRCLE, 8);
        plusHit_ = hit(root, PLUS_X - 32, ROW_Y - 32, 64, 64, onPlus, LV_RADIUS_CIRCLE, 8);
        minus_ = iconObj(root, Icon::Minus, 28, LATTE, 1.6f);
        plus_ = iconObj(root, Icon::Plus, 28, LATTE, 1.6f);
        placeIcon(minus_, MINUS_X, ROW_Y);
        placeIcon(plus_, PLUS_X, ROW_Y);
        for (int i = 0; i < PAGES; i++) {
            dots_[i] = box(root);
            setSize(dots_[i], 6, 6);
            setPos(dots_[i], CENTER - (PAGES - 1) * 8 + i * 16 - 3, DOTS_Y - 3);
            lv_obj_set_style_radius(dots_[i], LV_RADIUS_CIRCLE, LV_PART_MAIN);
            lv_obj_set_style_bg_color(dots_[i], CREAM, LV_PART_MAIN);
            lv_obj_set_style_bg_opa(dots_[i], LV_OPA_COVER, LV_PART_MAIN);
        }
        qr_ = groundQr(root, QR_SIZE, CREAM);
        setPos(qr_, CENTER - QR_SIZE / 2, QR_Y - QR_SIZE / 2);
        setVisible(qr_, false);
        sides_.create(root, Icon::ChevronLeft, Icon::ChevronRight, onPrevious, onNext, 0.8f);
        handle(root);
        shownPage_ = -1;
    }

    void update(const ViewModel &vm) override {
        const Setting s = static_cast<Setting>(page_);
        if (shownPage_ != page_) {
            shownPage_ = page_;
            setText(name_, NAMES[page_]);
            const bool web = s == Setting::WebApp;
            placeBaseline(name_, CENTER, web ? QR_NAME_BASE : NAME_BASE);
            setVisible(value_, !web);
            const bool toggle = isToggle(s);
            setVisible(hint_, toggle);
            setVisible(tapHit_, toggle);
            setVisible(minus_, !toggle && !web);
            setVisible(plus_, !toggle && !web);
            setVisible(minusHit_, !toggle && !web);
            setVisible(plusHit_, !toggle && !web);
            for (int i = 0; i < PAGES; i++) {
                lv_obj_set_style_bg_opa(dots_[i], i == page_ ? LV_OPA_COVER : opa(0.35f), LV_PART_MAIN);
                setPos(dots_[i], CENTER - (PAGES - 1) * 8 + i * 16 - 3, (web ? QR_DOTS_Y : DOTS_Y) - 3);
            }
        }
        // the Web app page: the device's address on Wi-Fi, the setup network's join code in AP mode (as Info)
        const bool web = s == Setting::WebApp;
        if (web && strcmp(qrShown_, vm.system.qrContent) != 0) {
            copyText(qrShown_, vm.system.qrContent);
            qrOk_ = qrShown_[0] != '\0' && lv_qrcode_update(qr_, qrShown_, strlen(qrShown_)) == LV_RES_OK;
        }
        char buf[24];
        const SystemVM &sys = vm.system;
        switch (s) {
        case Setting::Rotation:
            copyText(buf, sys.rotated ? "Upside down" : "Normal");
            break;
        case Setting::Brightness:
            snprintf(buf, sizeof buf, "%d %%", static_cast<int>(lroundf(sys.brightness * 100 / 16.0f)));
            break;
        case Setting::AlwaysOn:
            copyText(buf, sys.alwaysOn ? "On" : "Off");
            break;
        case Setting::Clock:
            copyText(buf, sys.clock24h ? "24 h" : "12 h");
            break;
        case Setting::AutoOff: {
            const int min = (sys.standbyTimeoutMs + 30000) / 60000;
            if (min <= 0)
                copyText(buf, "Never");
            else if (min < 60)
                snprintf(buf, sizeof buf, "%d min", min);
            else
                snprintf(buf, sizeof buf, "%d h", (min + 30) / 60);
            break;
        }
        default:
            buf[0] = '\0';
        }
        setVisible(qr_, web && qrOk_);
        setText(value_, buf);
        placeBaseline(value_, CENTER, VALUE_BASE);
        ctx_->disc->set(Disc::Kind::None, Icon::None, nullptr);
    }

    bool onSwipe(lv_dir_t dir) override {
        if (dir == LV_DIR_LEFT)
            step(1);
        else if (dir == LV_DIR_RIGHT)
            step(-1);
        else
            actions::settingsBack();
        return true;
    }

  private:
    static void step(int d) {
        if (!self_)
            return;
        self_->page_ = (self_->page_ + d + PAGES) % PAGES;
        actions::settingChange(Setting::Count, 0); // nothing to change: just render the new page now
    }
    static void onNext() { step(1); }
    static void onPrevious() { step(-1); }
    static void change(int dir) {
        if (self_)
            actions::settingChange(static_cast<Setting>(self_->page_), dir);
    }
    static void onTap() { change(0); }
    static void onMinus() { change(-1); }
    static void onPlus() { change(1); }

    static SettingsScreen *self_;
    int page_, shownPage_ = -1;
    lv_obj_t *name_ = nullptr, *value_ = nullptr, *hint_ = nullptr, *minus_ = nullptr, *plus_ = nullptr;
    lv_obj_t *tapHit_ = nullptr, *minusHit_ = nullptr, *plusHit_ = nullptr;
    lv_obj_t *dots_[PAGES] = {};
    lv_obj_t *qr_ = nullptr;
    char qrShown_[sizeof(SystemVM::qrContent)] = "";
    bool qrOk_ = false;
    Sides sides_;
};

SettingsScreen *SettingsScreen::self_ = nullptr;

} // namespace

std::unique_ptr<Screen> makeSettingsScreen() { return std::make_unique<SettingsScreen>(); }

void setSettingsFirstPage(int page) { g_firstPage = page >= 0 && page < PAGES ? page : 0; }

} // namespace anita
