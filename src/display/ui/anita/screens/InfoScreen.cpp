// Info (spec 4.12, screen-12-info.png): how to reach the web app, network and versions.
//
// Functions of the old EEZ InfoScreen and where they went:
//   "Open WebUI" / "Join WiFi" label        -> title "Scan to open AnitaMate" / "Scan to join the Wi-Fi"
//   QR code (updateAccessQrCode)            -> lv_qrcode with vm.system.qrContent (http://ip/ or the WIFI: join
//                                              string in AP mode), hidden with no Wi-Fi and no AP
//   "SSID: x . IP: y" line                  -> host figure + network line
//   display and controller versions         -> versions line
//   wifi / bluetooth / update icons         -> status slot (always shown here, spec 4.12)
//   menu icon (action_on_menu_click)        -> back control (actions::menu)
//   swipe up (action_on_screen_swipe)       -> swipeUpOpensMenu
#include "ScreenKit.h"
#include <cstring>

namespace anita {

namespace {

constexpr lv_coord_t QR_SIZE = 128; // x 176..304, y 104..232
constexpr lv_coord_t TEXT_W = 320;

// "v1.6.2" -> "1.6.2", so the line reads "Version 1.6.2" as in the mockup.
const char *bareVersion(const char *v) {
    if ((v[0] == 'v' || v[0] == 'V') && v[1] >= '0' && v[1] <= '9')
        return v + 1;
    return v;
}

class InfoScreen : public Screen {
  public:
    void create(lv_obj_t *root, const ViewModel &vm) override {
        const theme::Styles &s = theme::styles();
        status.create(root, nullptr, 24);

        title = theme::label(root, &s.state, "", TEXT_W);
        theme::placeCentered(title, 58);

        qr = lv_qrcode_create(root, QR_SIZE, theme::INK, theme::PAPER);
        lv_obj_set_pos(qr, 240 - QR_SIZE / 2, 104);
        lv_obj_add_flag(qr, LV_OBJ_FLAG_HIDDEN);

        host = theme::label(root, &s.figure, "", TEXT_W);
        lv_obj_set_style_text_color(host, theme::INK, LV_PART_MAIN);
        theme::placeCentered(host, 270);
        network = theme::label(root, &s.label, "", TEXT_W);
        theme::placeCentered(network, 306);
        versions = theme::label(root, &s.label, "", TEXT_W);
        theme::placeCentered(versions, 334);

        back.create(root, ActionCircle::Kind::Secondary, 240, 412, Glyph::ChevronLeft, nullptr, actions::menu);
    }

    void update(const ViewModel &vm) override {
        const SystemVM &sys = vm.system;
        const bool station = sys.wifi;
        const bool ap = sys.apActive;

        updateStatus(sys);
        updateQr(station || ap ? sys.qrContent : "");

        // spec 4.12 says "Scan to join the AnitaMate Wi-Fi", but at y 58 that line is 328 px wide and runs into
        // the round edge and the arc tops; the network line below names the Wi-Fi instead.
        theme::setText(title, station ? "Scan to open AnitaMate" : ap ? "Scan to join the Wi-Fi" : "Not connected");

        if (station) {
            // mDNS only runs on a station connection: show the name, or the IP when no name is set.
            const bool named = sys.hostname[0] != '\0' && sys.hostname[0] != '.';
            theme::setText(host, named ? sys.hostname : sys.ip);
            theme::setTextFmt(network, "%s, %s", sys.network, sys.ip);
        } else if (ap) {
            theme::setText(host, sys.ip); // captive portal address
            theme::setTextFmt(network, "Wi-Fi %s", sys.network);
        }
        theme::setVisible(host, station || ap);
        theme::setVisible(network, station || ap);

        const char *display = bareVersion(sys.displayVersion);
        const char *ctrl = bareVersion(sys.controllerVersion);
        if (ctrl[0] != '\0')
            theme::setTextFmt(versions, "Version %s, controller %s", display, ctrl);
        else
            theme::setTextFmt(versions, "Version %s", display);
    }

    bool swipeUpOpensMenu(const ViewModel &) const override { return true; }

  private:
    // Wi-Fi, Bluetooth (controller link) and update glyphs, as the old info screen showed them; "no Wi-Fi"
    // replaces the Wi-Fi glyph when there is neither a station connection nor the setup access point.
    void updateStatus(const SystemVM &sys) {
        Glyph glyphs[3];
        lv_color_t colors[3];
        int n = 0;
        if (sys.wifi || !sys.apActive)
            glyphs[n++] = sys.wifi ? Glyph::Wifi : Glyph::WifiOff;
        if (sys.controllerConnected)
            glyphs[n++] = Glyph::Bluetooth;
        if (sys.updateAvailable)
            glyphs[n++] = Glyph::Update;
        for (int i = 0; i < n; i++)
            colors[i] = theme::ROAST;
        status.set(glyphs, colors, n);
    }

    // Re-encodes the QR only when its content changes (lv_qrcode_update redraws the whole canvas).
    void updateQr(const char *content) {
        if (strcmp(qrShown, content) != 0) {
            copyText(qrShown, content);
            qrOk = qrShown[0] != '\0' && lv_qrcode_update(qr, qrShown, strlen(qrShown)) == LV_RES_OK;
        }
        theme::setVisible(qr, qrOk);
    }

    StatusSlot status;
    lv_obj_t *title = nullptr;
    lv_obj_t *qr = nullptr;
    char qrShown[sizeof(SystemVM::qrContent)] = "";
    bool qrOk = false;
    lv_obj_t *host = nullptr;
    lv_obj_t *network = nullptr;
    lv_obj_t *versions = nullptr;
    ActionCircle back;
};

} // namespace

std::unique_ptr<Screen> makeInfoScreen() { return std::unique_ptr<Screen>(new InfoScreen()); }

} // namespace anita
