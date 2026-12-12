// Round 13: the live boiler on top (TempTop Live), the profile's pressure graph where the hero was, and under it
// "93° · 36 g" (the profile's temperature, then the yield). The hero is kept for resting and Adjust.
// The coffee screen (spec v3.3, v3.4, round 9): heating, the ready moment, ready and between coffees, resting,
// cooling after steam, after a shot. One number, one line, one disc: the profile name at 152 (tap: the picker), the
// hero (the live boiler at 55 % while it travels, the target in full cream from the ready moment), the line ("↑ 93°",
// or "36 g" when ready, or the live weight with something on the scale: tap to tare), ‹ › at 35 % (also while heating, round 10), the
// handle back to the menu. Start exists only within the ready band; below it the disc is glass with a dimmed play.
// Also Adjust (Temp, Dose, Yield or Time, − +, the check saves) and the brew-anyway question.
#include "../widgets/PressureGraph.h"
#include "Parts.h"

#include <cstring>

namespace anita {

using namespace theme;
using namespace parts;

namespace {

class BrewScreen : public Screen {
  public:
    void create(lv_obj_t *root, const ViewModel &) override {
        status_.create(root, false);
        temp_.create(root, TempTop::Kind::Live);
        top_.create(root);
        name_ = label(root, FONT_N22, CREAM, "", 290);
        graph_.create(root, 116, 182, 364, 262, PressureGraph::Mode::Profile);
        nameHit_ = hit(root, 0, NAME_Y - 26, 10, 36, actions::profilesScreen, 18, 12);
        hero_.create(root);
        target_.create(root);
        yield_ = label(root, FONT_N20, LATTE);
        profTemp_ = label(root, FONT_N20, LATTE);
        profDot_ = dot(root, 4, LATTE);
        yieldHit_ = hit(root, 0, LINE_Y - 24, 10, 34, actions::adjust, 17, 14);
        clock_ = label(root, FONT_N20, LATTE);
        sides_.create(root, Icon::ChevronLeft, Icon::ChevronRight, actions::previousProfile, actions::nextProfile, 0.35f);
        adjSides_.create(root, Icon::Minus, Icon::Plus, actions::adjustLower, actions::adjustRaise, 1);
        static const char *const FIELDS[4] = {"Temp", "Dose", "Yield", "Time"};
        for (int i = 0; i < 4; i++) {
            field_[i] = label(root, FONT_N18, CREAM, FIELDS[i]);
            fieldHit_[i] = hit(root, 0, NAME_Y - 36, 10, 60, nullptr, -1);
        }
        parts::setAction(fieldHit_[0], [] { actions::adjustField(0); });
        parts::setAction(fieldHit_[1], [] { actions::adjustField(1); });
        parts::setAction(fieldHit_[2], [] { actions::adjustField(2); });
        parts::setAction(fieldHit_[3], [] { actions::adjustField(3); });
        fieldDot_ = dot(root, 4, CREAM);
        handleLine_ = handle(root);
    }

    void update(const ViewModel &vm) override {
        vm_ = &vm;
        if (vm.ui.brewAdjust) {
            showAdjust(vm);
            return;
        }
        adjSides_.setVisible(false);
        for (int i = 0; i < 4; i++) {
            setVisible(field_[i], false);
            setVisible(fieldHit_[i], false);
        }
        setVisible(fieldDot_, false);

        const bool ready = readyNow(vm);
        char buf[48];
        if (vm.local.resting && ready && !vm.ui.brewConfirmVisible) {
            // resting: only the ground and the bloom dim; the words stay at 60 %, Start stays live
            status_.setOpa(0);
            status_.update(vm);
            temp_.setVisible(false);
            graph_.setVisible(false);
            setVisible(profTemp_, false);
            setVisible(profDot_, false);
            top_.update(vm, false, false);
            setVisible(name_, false);
            setVisible(nameHit_, false);
            hero_.setVisible(true);
            hero_.set(deg(buf, sizeof buf, setTarget(vm)), Hero::Suffix::Degree);
            hero_.setOpa(0.6f);
            target_.setVisible(false);
            setVisible(yield_, false);
            setVisible(yieldHit_, false);
            setVisible(clock_, true);
            setText(clock_, vm.system.time);
            setOpa(clock_, opa(0.6f));
            placeBaseline(clock_, CENTER, LINE_Y);
            sides_.setVisible(false);
            setVisible(handleLine_, false);
            ctx_->disc->setCenterX(240);
            ctx_->disc2->set(Disc::Kind::None, Icon::None, nullptr);
            ctx_->disc->set(Disc::Kind::Solid, Icon::Play, actions::brewStart);
            return;
        }
        setVisible(clock_, false);
        setVisible(handleLine_, true);
        status_.setOpa(1);
        temp_.setVisible(true);
        status_.update(vm, temp_.update(vm));
        top_.update(vm, ready);

        // the profile name, or the question
        setVisible(name_, true);
        if (vm.ui.brewConfirmVisible) {
            setText(name_, "Brew anyway?");
            setVisible(nameHit_, false);
        } else {
            setText(name_, vm.selected.valid ? vm.selected.name : "");
            setVisible(nameHit_, vm.selected.valid);
            const lv_coord_t nw = textWidth(FONT_N22, lv_label_get_text(name_));
            setPos(nameHit_, CENTER - nw / 2 - 14, NAME_Y - 26);
            setWidth(nameHit_, nw + 28);
        }
        placeBaseline(name_, CENTER, NAME_Y);

        // round 13: the profile's graph where the hero was, 55 % while the boiler travels, full from the ready moment
        hero_.setVisible(false);
        graph_.setVisible(vm.selected.valid);
        graph_.setProfile(vm.selected);
        graph_.setOpa(ready ? 0.55f + 0.45f * appear(vm.local.readyAgeMs, 600) : 0.55f);
        target_.setVisible(false);

        // the line under it: the profile's temperature, a dot, then the yield (tap: adjust, or tare with a weight)
        {
            const bool scaleOn = vm.system.volumetricAvailable;
            const bool live = ready && (scaleOn || vm.scale.doseState != 0) && (vm.scale.weight > 0.3f || vm.local.tareFlash);
            if (live)
                snprintf(buf, sizeof buf, "%.1f g", static_cast<double>(vm.scale.weight));
            else if (vm.selected.volumetric)
                snprintf(buf, sizeof buf, "%d g", static_cast<int>(lroundf(vm.selected.targetWeight)));
            else
                snprintf(buf, sizeof buf, "%d s", static_cast<int>(lroundf(vm.selected.durationS)));
            char tb[12];
            setTextFmt(profTemp_, "%s\xC2\xB0", deg(tb, sizeof tb, vm.selected.temperature));
            setText(yield_, buf);
            setTextColor(yield_, live ? CREAM : LATTE);
            const float k = ready ? appear(vm.local.readyAgeMs, 500) : 0.55f;
            for (lv_obj_t *o : {yield_, profTemp_, profDot_})
                setOpa(o, opa(o == profDot_ ? 0.7f * k : k));
            const lv_coord_t tw = textWidth(FONT_N20, lv_label_get_text(profTemp_)), yw = textWidth(FONT_N20, buf);
            const lv_coord_t x0 = CENTER - (tw + 22 + yw) / 2;
            const bool show = vm.selected.valid && !vm.ui.brewConfirmVisible;
            for (lv_obj_t *o : {yield_, profTemp_, profDot_})
                setVisible(o, show);
            placeBaselineLeft(profTemp_, x0, LINE_Y);
            setPos(profDot_, x0 + tw + 9, LINE_Y - 9);
            placeBaselineLeft(yield_, x0 + tw + 22, LINE_Y);
            setVisible(yieldHit_, show && ready);
            setPos(yieldHit_, x0 + tw + 10, LINE_Y - 24);
            setWidth(yieldHit_, yw + 24);
            parts::setAction(yieldHit_, live ? (vm.scale.doseAvailable ? actions::setDose : actions::tare) : actions::adjust);
        }
        sides_.setVisible(!vm.ui.brewConfirmVisible && vm.ui.hasNextProfile); // round 10: profiles switch while heating too

        // the disc. Round 13 (owner: "both Flush and Start, I may not want to flush"): while a flush is due (entering
        // Brew, after every shot) Start and Flush sit side by side, Start at 186 (solid once in the band, starting
        // without a second confirmation) and Flush at 294; otherwise Start alone in the middle
        const int flushW = static_cast<int>(Warning::Flush);
        const bool flushDue = vm.warnings.warn[flushW] || vm.warnings.error[flushW];
        const bool pair = flushDue && heaterOn(vm) && !vm.ui.brewConfirmVisible;
        ctx_->disc->setCenterX(pair ? 186 : 240);
        if (pair)
            ctx_->disc2->set(Disc::Kind::Glass, Icon::Flush, actions::flushToCool);
        else
            ctx_->disc2->set(Disc::Kind::None, Icon::None, nullptr);
        if (vm.ui.brewConfirmVisible)
            ctx_->disc->set(Disc::Kind::Solid, Icon::Play, actions::warningIgnore);
        else if (pair)
            ctx_->disc->set(ready ? Disc::Kind::Solid : Disc::Kind::Glass, Icon::Play,
                            ready ? actions::brewStartAnyway : actions::hint, !ready);
        else if (ready)
            ctx_->disc->set(Disc::Kind::Solid, Icon::Play, actions::brewStart);
        else if (cooling(vm))
            ctx_->disc->set(Disc::Kind::Glass, Icon::Flush, actions::flushToCool);
        else if (heaterOn(vm))
            ctx_->disc->set(Disc::Kind::Glass, Icon::Play, actions::hint, true);
        else
            ctx_->disc->set(Disc::Kind::None, Icon::None, nullptr);
    }

    void tick(const ViewModel &vm, uint32_t) override {
        status_.tick(vm, lv_tick_get());
        // the ready moment fades the hero and the line in
        if (readyNow(vm) && vm.local.readyAgeMs < 700 && !vm.ui.brewAdjust)
            update(vm);
    }

    bool onSwipe(lv_dir_t dir) override {
        if (!vm_)
            return false;
        if (vm_->ui.brewAdjust) {
            if (dir == LV_DIR_LEFT || dir == LV_DIR_RIGHT) {
                const int n = vm_->selected.volumetric && vm_->system.volumetricAvailable ? 4 : 3;
                actions::adjustField((vm_->local.adjustField + (dir == LV_DIR_LEFT ? 1 : n - 1)) % n);
            } else {
                actions::adjustBack();
            }
            return true;
        }
        if (vm_->ui.brewConfirmVisible) {
            if (dir == LV_DIR_TOP || dir == LV_DIR_BOTTOM)
                actions::warningBack();
            return true;
        }
        if (dir == LV_DIR_LEFT)
            actions::nextProfile();
        else if (dir == LV_DIR_RIGHT)
            actions::previousProfile();
        else
            actions::menu();
        return true;
    }

  private:
    void showAdjust(const ViewModel &vm) {
        status_.setOpa(0);
        status_.update(vm);
        temp_.setVisible(false);
        graph_.setVisible(false);
        hero_.setVisible(true);
        setVisible(profTemp_, false);
        setVisible(profDot_, false);
        top_.update(vm, false, false);
        setVisible(name_, false);
        setVisible(nameHit_, false);
        target_.setVisible(false);
        setVisible(yield_, false);
        setVisible(yieldHit_, false);
        setVisible(clock_, false);
        sides_.setVisible(false);
        adjSides_.setVisible(true);
        setVisible(handleLine_, true);
        const bool byWeight = vm.selected.volumetric && vm.system.volumetricAvailable;
        setText(field_[2], byWeight ? "Yield" : "Time");
        const int nf = byWeight ? 4 : 3; // Time stays the fourth word only beside Yield
        const int active = vm.local.adjustField < nf ? vm.local.adjustField : 2;
        constexpr float GAP = 22;
        float W = 0;
        float ws[4];
        for (int i = 0; i < nf; i++) {
            ws[i] = textWidth(FONT_N18, lv_label_get_text(field_[i]));
            W += ws[i] + (i ? GAP : 0);
        }
        setVisible(field_[3], false);
        setVisible(fieldHit_[3], false);
        float x = CENTER - W / 2;
        for (int i = 0; i < nf; i++) {
            setVisible(field_[i], true);
            setVisible(fieldHit_[i], true);
            placeBaselineLeft(field_[i], static_cast<lv_coord_t>(lroundf(x)), NAME_Y);
            setOpa(field_[i], opa(i == active ? 1.0f : 0.45f));
            setPos(fieldHit_[i], static_cast<lv_coord_t>(x - GAP / 2), NAME_Y - 36);
            setWidth(fieldHit_[i], static_cast<lv_coord_t>(ws[i] + GAP));
            if (i == active) {
                setVisible(fieldDot_, true);
                setPos(fieldDot_, static_cast<lv_coord_t>(lroundf(x + ws[i] / 2 - 2)), NAME_Y + 10);
            }
            x += ws[i] + GAP;
        }
        char buf[16];
        hero_.setOpa(1);
        switch (active) {
        case 0:
            hero_.set(deg(buf, sizeof buf, vm.selected.temperature), Hero::Suffix::Degree);
            break;
        case 1:
            snprintf(buf, sizeof buf, "%.1f", static_cast<double>(vm.selected.dose));
            hero_.set(buf, Hero::Suffix::Unit, "g");
            break;
        case 3:
            snprintf(buf, sizeof buf, "%d", static_cast<int>(lroundf(vm.selected.durationS)));
            hero_.set(buf, Hero::Suffix::Unit, "s");
            break;
        default:
            if (byWeight) {
                snprintf(buf, sizeof buf, "%d", static_cast<int>(lroundf(vm.selected.targetWeight)));
                hero_.set(buf, Hero::Suffix::Unit, "g");
            } else {
                snprintf(buf, sizeof buf, "%d", static_cast<int>(lroundf(vm.selected.durationS)));
                hero_.set(buf, Hero::Suffix::Unit, "s");
            }
            break;
        }
        ctx_->disc->setCenterX(240);
        ctx_->disc2->set(Disc::Kind::None, Icon::None, nullptr);
        ctx_->disc->set(Disc::Kind::Solid, Icon::Check, actions::adjustSave);
    }

    const ViewModel *vm_ = nullptr;
    StatusRow status_;
    TempTop temp_;
    TopLine top_;
    Hero hero_;
    PressureGraph graph_;
    TargetLine target_;
    Sides sides_, adjSides_;
    lv_obj_t *name_ = nullptr, *nameHit_ = nullptr, *yield_ = nullptr, *yieldHit_ = nullptr, *clock_ = nullptr;
    lv_obj_t *profTemp_ = nullptr, *profDot_ = nullptr;
    lv_obj_t *field_[4] = {}, *fieldHit_[4] = {}, *fieldDot_ = nullptr;
    lv_obj_t *handleLine_ = nullptr;
};

} // namespace

std::unique_ptr<Screen> makeBrewScreen() { return std::make_unique<BrewScreen>(); }

} // namespace anita
