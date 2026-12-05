// Welcome, first run (spec 4.14, screen-14-welcome.png).
//
// Functions of the old EEZ WelcomeScreen, all kept:
//   - "Welcome to" + logo
//   - setup QR (qrcodeWelcome): the Wi-Fi join string in AP mode, the device URL on Wi-Fi; the old default
//     "WIFI:S:AnitaMate;;;;" while neither is known
//   - "Scan the QR Code to start setting up your machine" (now "Scan to set up Wi-Fi and your machine")
//   - Continue (action_on_welcome_continue -> onWelcomeContinue), hidden while the system is not ready
//   - system.error_label while the system is not ready (now reworded, with its second line)
// Dropped on purpose: the Wi-Fi / Bluetooth / update status icons at the top; the logo takes that slot, and on a
// first run the panel has nothing to report there yet.
// The welcome also leaves by itself when the setup wizard finishes (AnitaUI, settings:changed).
#include "ScreenKit.h"
#include "SystemStateText.h"
#include <cstring>

namespace anita {

namespace {

constexpr lv_coord_t LOGO_Y = 68;
constexpr lv_coord_t LOGO_D = 52;
constexpr lv_coord_t TITLE_TOP = 104;
constexpr lv_coord_t LINE_TOP = 148;
constexpr lv_coord_t QR_X = 184;
constexpr lv_coord_t QR_Y = 186;
constexpr lv_coord_t QR_SIZE = 112;
constexpr lv_coord_t CONTINUE_Y = 362;
constexpr lv_coord_t CONTINUE_D = 64;
constexpr lv_coord_t CAPTION_TOP = 432;
constexpr lv_coord_t STATE_TOP = 330;  // replaces Continue while the system is not ready
constexpr lv_coord_t DETAIL_TOP = 364;
constexpr lv_coord_t STATE_MAX_W = 360;
constexpr lv_coord_t DETAIL_MAX_W = 320;

// What the old QR showed before the first update (EEZ default text): join the AnitaMate access point.
constexpr const char *DEFAULT_QR = "WIFI:S:AnitaMate;;;;";

class WelcomeScreen : public Screen {
  public:
    void create(lv_obj_t *root, const ViewModel &) override {
        const theme::Styles &s = theme::styles();
        createLogo(root, theme::CENTER, LOGO_Y, LOGO_D);

        lv_obj_t *title = theme::label(root, &s.title, "Welcome to AnitaMate");
        theme::placeCentered(title, TITLE_TOP);
        lv_obj_t *line = theme::label(root, &s.label, "Scan to set up Wi-Fi and your machine");
        theme::placeCentered(line, LINE_TOP);

        qr = lv_qrcode_create(root, QR_SIZE, theme::INK, theme::PAPER);
        lv_obj_set_pos(qr, QR_X, QR_Y);
        lv_obj_clear_flag(qr, LV_OBJ_FLAG_CLICKABLE);

        next.create(root, ActionCircle::Kind::Primary, theme::CENTER, CONTINUE_Y, Glyph::ChevronRight, "Continue",
                    actions::welcomeContinue, CAPTION_TOP, CONTINUE_D);

        state = theme::label(root, &s.state, "", STATE_MAX_W);
        theme::placeCentered(state, STATE_TOP);
        theme::setVisible(state, false);
        detail = theme::label(root, &s.label, "", DETAIL_MAX_W);
        theme::placeCentered(detail, DETAIL_TOP);
        theme::setVisible(detail, false);
    }

    void update(const ViewModel &vm) override {
        const char *content = vm.system.qrContent[0] != '\0' ? vm.system.qrContent : DEFAULT_QR;
        if (strcmp(qrShown, content) != 0) {
            copyText(qrShown, content);
            lv_qrcode_update(qr, qrShown, strlen(qrShown));
        }

        // Continue needs a ready system (old: hidden by system.error); the reason takes its place.
        const bool ready = vm.system.state == SystemState::Ready;
        next.setVisible(ready);
        char buf[48];
        const SystemStateText st = ready ? SystemStateText() : systemStateText(vm.system, buf, sizeof(buf));
        theme::setText(state, st.line);
        theme::setVisible(state, st.line[0] != '\0');
        theme::setText(detail, st.detail);
        theme::setVisible(detail, st.detail[0] != '\0');
    }

    void updateArcs(const ViewModel &, SideArcs &arcs) override {
        arcs.temperature.setMode(SideScale::Mode::Idle);
        arcs.temperature.setSetpoint(NAN);
        arcs.pressure.setMode(SideScale::Mode::Idle);
        arcs.pressure.setSetpoint(NAN);
    }

  private:
    lv_obj_t *qr = nullptr;
    char qrShown[sizeof(SystemVM::qrContent)] = "";
    ActionCircle next;
    lv_obj_t *state = nullptr;
    lv_obj_t *detail = nullptr;
};

} // namespace

std::unique_ptr<Screen> makeWelcomeScreen() { return std::unique_ptr<Screen>(new WelcomeScreen()); }

} // namespace anita
