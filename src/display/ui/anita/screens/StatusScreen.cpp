// Round 13: the live boiler on top (TempTop Shot), one graph (the live pressure over the profile's, PressureGraph) where
// the flower's centre was, and after the shot the advice under the verdict. No chart page, no tap; Done stays until a
// swipe up or down, Again or Steam.
// Brewing, Done and Flush (spec v3.3, round 9). Brewing: the phase word at 72, the Bloom opening with the grams,
// "27 s │ 31.0 g" at 328 (the seconds turn sage in the window, coral after), the glass Stop disc; the weight on the
// right edge arc. Done: a dot and one word (Good, Fast, Slow, Short), "87° ↑ 93°" above it while the boiler recovers,
// the pair; no discs for 1.5 s, then two side by side (round 11): Again at 186 (glass with a dimmed play until the
// boiler is back in the band, then solid play) and a glass Steam at 294; the handle goes to the menu. A tap elsewhere
// (or 30 s) goes back to Brew. A swipe left (or a tap on the flower) shows the chart.
// Flush: "Flush", the seconds left, the glass Stop.
#include "../ShotRecorder.h"
#include "../widgets/PressureGraph.h"
#include "Parts.h"

namespace anita {

using namespace theme;
using namespace parts;

namespace {

constexpr uint32_t DONE_DISC_MS = 1500;
constexpr lv_coord_t X = 226, GAP = 18;

class StatusScreen : public Screen {
  public:
    void create(lv_obj_t *root, const ViewModel &) override {
        // flush
        status_.create(root, false);
        flushTemp_.create(root, TempTop::Kind::Full);
        flushWord_ = label(root, FONT_N22, CREAM, "Flush");
        placeBaseline(flushWord_, CENTER, NAME_Y);
        flushHero_.create(root);
        // shot
        graph_.create(root, 116, 134, 364, 230, PressureGraph::Mode::Shot);
        shotTemp_.create(root, TempTop::Kind::Shot);
        advice_ = label(root, FONT_N16, LATTE);
        adviceHit_ = hit(root, 0, TOP_Y - 8, 10, 36, actions::grindSet, 18, 10);
        phase_ = label(root, FONT_N18, LATTE);
        bt_ = iconObj(root, Icon::Bluetooth, 14, LATTE, 1.6f, opa(0.45f));
        btSlash_ = iconObj(root, Icon::Slash, 14, LATTE, 1.6f, opa(0.8f));
        verdictDot_ = dot(root, 7, SAGE);
        verdict_ = label(root, FONT_N18, CREAM);
        secs_ = label(root, FONT_PAIR, CREAM);
        secsUnit_ = label(root, FONT_N20, LATTE, "s");
        divider_ = box(root);
        setSize(divider_, 2, 42);
        lv_obj_set_style_bg_color(divider_, CREAM, 0);
        lv_obj_set_style_bg_opa(divider_, opa(0.35f), 0);
        lv_obj_set_style_radius(divider_, 1, 0);
        setPos(divider_, X - 1, PAIR_Y - 42);
        tilde_ = label(root, FONT_UNIT, LATTE, "~");
        grams_ = label(root, FONT_PAIR, CREAM);
        gramsUnit_ = label(root, FONT_N20, LATTE, "g");
        sW_ = textWidth(FONT_N20, "s");
        gW_ = textWidth(FONT_N20, "g");
        handle_ = handle(root);
        setVisible(handle_, false);
    }

    void update(const ViewModel &vm) override {
        vm_ = &vm;
        const BrewVM &b = vm.brew;
        const bool flush = b.valid && b.isUtility;
        // ---- flush ----
        status_.setOpa(flush ? 1 : 0);
        flushTemp_.setVisible(flush);
        status_.update(vm, flush ? flushTemp_.update(vm) : 0);
        setVisible(flushWord_, flush);
        flushHero_.setVisible(flush);
        if (flush) {
            hideShot();
            setVisible(handle_, false);
            ctx_->disc2->set(Disc::Kind::None, Icon::None, nullptr);
            const float left = fmaxf(0, b.targetTimeS - b.elapsedMs / 1000.0f);
            char buf[8];
            snprintf(buf, sizeof buf, "%d", static_cast<int>(ceilf(left)));
            flushHero_.set(buf, Hero::Suffix::Unit, "s");
            ctx_->disc->set(b.active ? Disc::Kind::Glass : Disc::Kind::None, Icon::StopLine, actions::brewStop);
            if (!b.active && !finished_) { // the drain is over: back where the flush started
                finished_ = true;
                actions::finishShot();
            }
            return;
        }
        // ---- shot ----
        const bool done = !b.active && b.valid;
        // round 13: one graph, the live pressure over the profile's (no detailed chart, no tap on it)
        graph_.setVisible(true);
        graph_.setProfile(vm.selected);
        graph_.setShot(ctx_->shots, !done);
        shotTemp_.setVisible(true);
        shotTemp_.update(vm);

        const float t = b.elapsedMs / 1000.0f;
        // judged by the profile's typical time (its phases end on targets, so their sum is only a maximum)
        const float T = judgedTimeS(vm);
        const int zone = t < 0.85f * T ? 0 : (t <= 1.1f * T ? 1 : 2);
        const lv_color_t zc[3] = {CREAM, SAGE, CORAL};
        char buf[32];
        if (!done) {
            setVisible(phase_, true);
            setVisible(verdict_, false);
            setVisible(verdictDot_, false);
            setVisible(advice_, false);
            setVisible(adviceHit_, false);
            setText(phase_, b.phaseName[0] ? b.phaseName : "Brewing");
            // without a scale a struck glyph sits beside the phase word
            const bool noScale = !b.volumetric;
            const lv_coord_t w = textWidth(FONT_N18, lv_label_get_text(phase_)), W = w + (noScale ? 22 : 0);
            placeBaselineLeft(phase_, CENTER - W / 2, TOP_Y - 8);
            setVisible(bt_, noScale);
            setVisible(btSlash_, noScale);
            if (noScale) {
                placeIcon(bt_, CENTER - W / 2 + w + 13, TOP_Y - 14);
                placeIcon(btSlash_, CENTER - W / 2 + w + 13, TOP_Y - 14);
            }
        } else {
            setVisible(bt_, false);
            setVisible(btSlash_, false);
            setVisible(phase_, vm.local.message[0] != '\0');
            if (vm.local.message[0]) {
                setText(phase_, vm.local.message);
                placeBaseline(phase_, CENTER, TOP_Y - 8);
            }
            const bool shortShot = b.volumetric && b.currentWeight < 3;
            const char *word = shortShot ? "Short" : (zone == 0 ? "Fast" : zone == 1 ? "Good" : "Slow");
            const lv_color_t col = shortShot ? LATTE : (zone == 0 ? LATTE : zone == 1 ? SAGE : CORAL);
            setVisible(verdict_, !vm.local.message[0]);
            setVisible(verdictDot_, !vm.local.message[0]);
            setText(verdict_, word);
            setBg(verdictDot_, col);
            const lv_coord_t w = textWidth(FONT_N18, word), x0 = CENTER - (w + 14) / 2;
            setPos(verdictDot_, x0, TOP_Y - 14 - 3);
            placeBaselineLeft(verdict_, x0 + 14, TOP_Y - 8);
            // round 13: under the verdict, what to change next (none for a short shot)
            // with the dial position known (the web app's Grinder), the advice says where to turn it, and Set
            // (tap the line) saves the new position once it is turned
            const bool dial = !shortShot && vm.local.grindTo > 0 && vm.local.grindFrom > 0;
            char tipBuf[48];
            // grind advice only for a shot the cup stopped (weight or ratio): stopped by hand or by time says nothing
            const char *tip = shortShot || !b.endedOnWeight ? ""
                              : zone == 0 ? "Grind finer next time" : zone == 1 ? "Keep the grind" : "Grind coarser next time";
            if (dial) {
                snprintf(tipBuf, sizeof tipBuf, "%s %g to %g  \xC2\xB7  Set", vm.local.grindTo < vm.local.grindFrom ? "Finer:" : "Coarser:",
                         static_cast<double>(vm.local.grindFrom), static_cast<double>(vm.local.grindTo));
                tip = tipBuf;
            }
            setText(advice_, tip);
            setTextColor(advice_, dial ? HONEY : LATTE);
            placeBaseline(advice_, CENTER, TOP_Y + 18);
            const bool showTip = tip[0] != '\0' && !vm.local.message[0];
            setVisible(advice_, showTip);
            const lv_coord_t aw = textWidth(FONT_N16, tip);
            setVisible(adviceHit_, showTip && dial);
            setPos(adviceHit_, CENTER - aw / 2 - 12, TOP_Y + 18 - 26);
            setWidth(adviceHit_, aw + 24);
        }
        // the pair "27 s │ 31.0 g"
        snprintf(buf, sizeof buf, "%d", static_cast<int>(t + 1e-4f));
        setText(secs_, buf);
        setTextColor(secs_, zc[zone]);
        const lv_coord_t secsEnd = X - GAP - sW_ - 5;
        placeBaselineLeft(secs_, secsEnd - textWidth(FONT_PAIR, buf), PAIR_Y);
        placeBaselineLeft(secsUnit_, X - GAP - sW_, PAIR_Y);
        const bool est = !b.volumetric;
        lv_coord_t gx = X + GAP;
        setVisible(tilde_, est);
        if (est) {
            placeBaselineLeft(tilde_, gx, PAIR_Y);
            gx += textWidth(FONT_UNIT, "~") + 3;
        }
        if (est)
            snprintf(buf, sizeof buf, "%d", static_cast<int>(lroundf(fmaxf(0, b.currentWeight))));
        else
            snprintf(buf, sizeof buf, "%.1f", static_cast<double>(fmaxf(0, b.currentWeight)));
        setText(grams_, buf);
        placeBaselineLeft(grams_, gx, PAIR_Y);
        placeBaselineLeft(gramsUnit_, gx + textWidth(FONT_PAIR, buf) + 5, static_cast<lv_coord_t>(lroundf(PAIR_Y - 20 * 0.24f)));
        for (lv_obj_t *o : {secs_, secsUnit_, divider_, grams_, gramsUnit_})
            setVisible(o, true);

        // the discs: Stop while brewing; after Done, Again and Steam side by side, and the handle to the menu
        const bool after = done && vm.local.doneAgeMs >= DONE_DISC_MS;
        setVisible(handle_, done);
        if (after) {
            ctx_->disc->setCenterX(186);
            ctx_->disc2->set(Disc::Kind::Glass, Icon::Jug, actions::doneSteam);
        } else {
            ctx_->disc2->set(Disc::Kind::None, Icon::None, nullptr);
        }
        if (!done)
            ctx_->disc->set(Disc::Kind::Glass, Icon::StopLine, actions::brewStop);
        else if (!after)
            ctx_->disc->set(Disc::Kind::None, Icon::None, nullptr);
        else if (readyNow(vm))
            ctx_->disc->set(Disc::Kind::Solid, Icon::Play, actions::brewStart);
        else
            ctx_->disc->set(Disc::Kind::Glass, Icon::Play, actions::hint, true);
        // Done stays until a swipe or Again/Steam (owner: "I was still looking at the shot"); no timeout
    }

    void tick(const ViewModel &vm, uint32_t) override {
        if (vm.brew.isUtility)
            status_.tick(vm, lv_tick_get());
    }

    // Round 13: the graph is always there, so a tap does nothing; after the shot a swipe up or down leaves.
    bool onSwipe(lv_dir_t dir) override {
        if (!vm_ || vm_->brew.isUtility)
            return true;
        if ((dir == LV_DIR_TOP || dir == LV_DIR_BOTTOM) && vm_->brew.valid && !vm_->brew.active)
            actions::doneMenu();
        return true;
    }

  private:
    void hideShot() {
        for (lv_obj_t *o : {phase_, bt_, btSlash_, verdict_, verdictDot_, advice_, adviceHit_, secs_, secsUnit_, divider_, tilde_, grams_, gramsUnit_})
            setVisible(o, false);
        graph_.setVisible(false);
        shotTemp_.setVisible(false);
    }

    const ViewModel *vm_ = nullptr;
    StatusRow status_;
    TempTop flushTemp_;
    lv_obj_t *flushWord_ = nullptr;
    Hero flushHero_;
    PressureGraph graph_;
    TempTop shotTemp_;
    lv_obj_t *bt_ = nullptr, *btSlash_ = nullptr;
    lv_obj_t *phase_ = nullptr, *verdict_ = nullptr, *verdictDot_ = nullptr, *advice_ = nullptr, *adviceHit_ = nullptr;
    lv_obj_t *secs_ = nullptr, *secsUnit_ = nullptr, *divider_ = nullptr, *tilde_ = nullptr, *grams_ = nullptr,
             *gramsUnit_ = nullptr;
    lv_coord_t sW_ = 0, gW_ = 0;
    lv_obj_t *handle_ = nullptr;
    bool finished_ = false;
};

} // namespace

std::unique_ptr<Screen> makeStatusScreen() { return std::make_unique<StatusScreen>(); }

} // namespace anita
