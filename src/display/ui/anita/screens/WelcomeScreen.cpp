// First run (spec v3.3): "AnitaMate" in Fraunces at 104, the setup network's QR on a cream plate, "Scan to set up
// Wi-Fi", and the solid › disc to skip. Shown until the setup wizard finishes or is skipped.
#include "Parts.h"

#include <cstring>

namespace anita {

using namespace theme;
using namespace parts;

lv_obj_t *plateQr(lv_obj_t *parent, lv_coord_t size);

namespace {

constexpr lv_coord_t QR_SIZE = 100;

class WelcomeScreen : public Screen {
  public:
    void create(lv_obj_t *root, const ViewModel &) override {
        lv_obj_t *brand = label(root, FONT_BRAND, CREAM, "AnitaMate");
        placeBaseline(brand, CENTER, 104);
        // a cream plate with a quiet zone around the code
        plate_ = box(root);
        setPos(plate_, CENTER - 60, 206 - 60);
        setSize(plate_, 120, 120);
        lv_obj_set_style_radius(plate_, 16, 0);
        lv_obj_set_style_bg_color(plate_, CREAM, 0);
        lv_obj_set_style_bg_opa(plate_, LV_OPA_COVER, 0);
        qr_ = plateQr(root, QR_SIZE);
        setPos(qr_, CENTER - QR_SIZE / 2, 206 - QR_SIZE / 2);
        caption_ = label(root, FONT_N20, LATTE, "Scan to set up Wi-Fi");
        placeBaseline(caption_, CENTER, 306);
    }

    void update(const ViewModel &vm) override {
        const char *content = vm.system.qrContent[0] ? vm.system.qrContent : "WIFI:S:AnitaMate;;;;";
        if (strcmp(shown_, content) != 0) {
            copyText(shown_, content);
            lv_qrcode_update(qr_, shown_, strlen(shown_));
        }
        setText(caption_, vm.system.state == SystemState::WaitingController ? "Connecting" : "Scan to set up Wi-Fi");
        placeBaseline(caption_, CENTER, 306);
        ctx_->disc->set(Disc::Kind::Solid, Icon::ChevronRight, actions::welcomeContinue);
    }

  private:
    lv_obj_t *plate_ = nullptr, *qr_ = nullptr, *caption_ = nullptr;
    char shown_[sizeof(SystemVM::qrContent)] = "";
};

} // namespace

std::unique_ptr<Screen> makeWelcomeScreen() { return std::make_unique<WelcomeScreen>(); }

} // namespace anita
