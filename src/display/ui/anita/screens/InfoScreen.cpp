// Info (round 9): only the QR code, 236 px, centred at (240, 232), in cream straight on the ground (no plate), and the
// handle; a swipe up or down goes back to where it was opened (round 13: the handle is only a sign). The device's address on Wi-Fi, the join code of the setup network in AP mode.
#include "Parts.h"

#include <cstring>

namespace anita {

using namespace theme;
using namespace parts;

// A QR code drawn in colour on a transparent ground (the light modules let the copper through). Shared with the
// Settings screen's Web app page.
lv_obj_t *groundQr(lv_obj_t *parent, lv_coord_t size, lv_color_t color) {
    lv_obj_t *qr = lv_qrcode_create(parent, size, color, lv_color_black());
    lv_img_dsc_t *img = lv_canvas_get_img(qr);
    auto *palette = reinterpret_cast<lv_color32_t *>(const_cast<uint8_t *>(img->data));
    palette[1].ch.alpha = 0;
    return qr;
}

namespace {

constexpr lv_coord_t QR_SIZE = 212; // the code inside the 236 px the quiet zone leaves

class InfoScreen : public Screen {
  public:
    void create(lv_obj_t *root, const ViewModel &) override {
        qr_ = groundQr(root, QR_SIZE, CREAM);
        setPos(qr_, CENTER - QR_SIZE / 2, 232 - QR_SIZE / 2);
        setVisible(qr_, false);
        handle(root);
    }

    void update(const ViewModel &vm) override {
        if (strcmp(shown_, vm.system.qrContent) != 0) {
            copyText(shown_, vm.system.qrContent);
            ok_ = shown_[0] != '\0' && lv_qrcode_update(qr_, shown_, strlen(shown_)) == LV_RES_OK;
        }
        setVisible(qr_, ok_);
        ctx_->disc->set(Disc::Kind::None, Icon::None, nullptr);
    }

    bool onSwipe(lv_dir_t dir) override {
        if (dir == LV_DIR_TOP || dir == LV_DIR_BOTTOM)
            actions::infoBack();
        return true;
    }

  private:
    lv_obj_t *qr_ = nullptr;
    char shown_[sizeof(SystemVM::qrContent)] = "";
    bool ok_ = false;
};

} // namespace

std::unique_ptr<Screen> makeInfoScreen() { return std::make_unique<InfoScreen>(); }

// Shared with the welcome screen: a QR on a cream plate (deep modules).
lv_obj_t *plateQr(lv_obj_t *parent, lv_coord_t size) { return lv_qrcode_create(parent, size, DEEP, CREAM); }

} // namespace anita
