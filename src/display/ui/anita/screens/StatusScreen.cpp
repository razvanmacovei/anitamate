// Brewing, Done and Flush (spec v3.3, round 9). Brewing: the phase word at 72, the Bloom opening with the grams,
// "27 s │ 31.0 g" at 328 (the seconds turn sage in the window, coral after), the glass Stop disc; the weight on the
// right edge arc. Done: a dot and one word (Good, Fast, Slow, Short), "87° ↑ 93°" above it while the boiler recovers,
// the pair; no discs for 1.5 s, then two side by side (round 11): Again at 186 (glass with a dimmed play until the
// boiler is back in the band, then solid play) and a glass Steam at 294; the handle goes to the menu. A tap elsewhere
// (or 30 s) goes back to Brew. A swipe left (or a tap on the flower) shows the chart.
// Flush: "Flush", the seconds left, the glass Stop.
#include "../ShotRecorder.h"
#include "../widgets/ShotChart.h"
#include "Parts.h"

namespace anita {

using namespace theme;
using namespace parts;

namespace {

constexpr uint32_t DONE_DISC_MS = 1500, DONE_BACK_MS = 30000;
constexpr lv_coord_t X = 226, GAP = 18;

class StatusScreen : public Screen {
  public:
    void create(lv_obj_t *root, const ViewModel &) override {
        // flush
        status_.create(root, false);
        flushWord_ = label(root, FONT_N22, CREAM, "Flush");
        placeBaseline(flushWord_, CENTER, NAME_Y);
        flushHero_.create(root);
        // shot
        chart_.create(root, 96, 110, 400, 256);
        chart_.setRecorder(ctx_->shots);
        chartHit_ = hit(root, 110, 70, 260, 260, [] { actions::toggleChart(); }, -1);
        phase_ = label(root, FONT_N18, LATTE);
        bt_ = iconObj(root, Icon::Bluetooth, 14, LATTE, 1.6f, opa(0.45f));
        btSlash_ = iconObj(root, Icon::Slash, 14, LATTE, 1.6f, opa(0.8f));
        verdictDot_ = dot(root, 7, SAGE);
        verdict_ = label(root, FONT_N18, CREAM);
        rise_.create(root, FONT_N16, TOP_Y - 34);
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
        handle_ = handle(root, actions::doneMenu);
        handle_.setVisible(false);
    }

    void update(const ViewModel &vm) override {
        vm_ = &vm;
        const BrewVM &b = vm.brew;
        const bool flush = b.valid && b.isUtility;
        // ---- flush ----
        status_.setOpa(flush ? 1 : 0);
        status_.update(vm);
        setVisible(flushWord_, flush);
        flushHero_.setVisible(flush);
        if (flush) {
            hideShot();
            handle_.setVisible(false);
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
        const bool chart = vm.local.chart;
        setVisible(chart_.obj(), chart);
        if (chart)
            chart_.refresh();
        setVisible(chartHit_, true); // a tap on the shot opens or closes the graph, also after it ends
        setPos(chartHit_, chart ? 86 : 110, chart ? 100 : 70);
        setSize(chartHit_, chart ? 324 : 260, chart ? 180 : 200);

        const float t = b.elapsedMs / 1000.0f;
        const float T = b.targetTimeS > 0 ? b.targetTimeS : 30;
        const int zone = t < 0.85f * T ? 0 : (t <= 1.1f * T ? 1 : 2);
        const lv_color_t zc[3] = {CREAM, SAGE, CORAL};
        char buf[32];
        if (!done) {
            setVisible(phase_, true);
            setVisible(verdict_, false);
            setVisible(verdictDot_, false);
            rise_.setVisible(false);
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
            rise_.setVisible(warming(vm));
            if (warming(vm))
                rise_.update(vm.boiler.currentTemp, setTarget(vm), true);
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
        handle_.setVisible(done);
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
        // back by itself after 30 s, unless the graph is open (someone is reading it)
        if (done && !chart && vm.local.doneAgeMs >= DONE_BACK_MS && !finished_ && vm.local.doneAgeMs < 100000) {
            finished_ = true;
            actions::finishShot();
        }
    }

    void tick(const ViewModel &vm, uint32_t) override {
        if (vm.brew.isUtility)
            status_.tick(vm, lv_tick_get());
    }

    // After a shot a tap anywhere opens or closes the graph; leaving is a swipe up or down (or Again, Steam, 30 s).
    void onBackgroundTap() override {
        if (vm_ && vm_->brew.valid && !vm_->brew.active && !vm_->brew.isUtility)
            actions::toggleChart();
    }

    bool onSwipe(lv_dir_t dir) override {
        if (!vm_ || vm_->brew.isUtility)
            return true;
        if (dir == LV_DIR_LEFT && !vm_->local.chart)
            actions::toggleChart();
        else if (dir == LV_DIR_RIGHT && vm_->local.chart)
            actions::toggleChart();
        else if ((dir == LV_DIR_TOP || dir == LV_DIR_BOTTOM) && vm_->brew.valid && !vm_->brew.active)
            actions::doneMenu();
        return true;
    }

  private:
    void hideShot() {
        for (lv_obj_t *o : {phase_, bt_, btSlash_, verdict_, verdictDot_, secs_, secsUnit_, divider_, tilde_, grams_, gramsUnit_, chartHit_, chart_.obj()})
            setVisible(o, false);
        rise_.setVisible(false);
    }

    const ViewModel *vm_ = nullptr;
    StatusRow status_;
    lv_obj_t *flushWord_ = nullptr;
    Hero flushHero_;
    ShotChart chart_;
    lv_obj_t *bt_ = nullptr, *btSlash_ = nullptr;
    lv_obj_t *chartHit_ = nullptr, *phase_ = nullptr, *verdict_ = nullptr, *verdictDot_ = nullptr;
    RiseLine rise_;
    lv_obj_t *secs_ = nullptr, *secsUnit_ = nullptr, *divider_ = nullptr, *tilde_ = nullptr, *grams_ = nullptr,
             *gramsUnit_ = nullptr;
    lv_coord_t sW_ = 0, gW_ = 0;
    Handle handle_;
    bool finished_ = false;
};

} // namespace

std::unique_ptr<Screen> makeStatusScreen() { return std::make_unique<StatusScreen>(); }

} // namespace anita
