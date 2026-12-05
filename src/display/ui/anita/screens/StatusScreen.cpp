// Status (spec 4.6 brewing, 4.7 done, 4.8 chart mode; screen-06/07/08).
//
// Two views on one screen, swapped by vm.ui.chartMode (the "While brewing, show" setting):
//   progress view  phase line, live pair "32 s | 36 g" (time alone in hero 112 without a scale), ruler to the
//                  target with the phase mark and the target figure, "Phase 2 of 2, 9 bar", stop. When the
//                  shot is finished the same view becomes Done: hero final yield, full ruler, summary sentence
//                  "In 31 s, from 18.0 g, ratio 1 : 2.2", check.
//   chart view     elapsed "24 s", phase line, recorder trace (pressure, flow, weight), live legend
//                  "8.9 bar  2.1 g/s  21.6 g" (peak pressure and average flow once the shot is done), stop / check.
//
// Every function of the old EEZ StatusScreen, and where it is now:
//   pauseButton / pauseButton_1 (onBrewCancel)     stop circle in both views, actions::brewCancel (no pause
//                                                  exists in the controller; the old "pause" already stopped)
//   checkButton / checkButton_1 (onBrewCancel)     the same circle shows a check when finished
//   currentDuration ("31.2 g / 0:24")              live pair (time | weight), time alone without a scale
//   processVolume ("%.1f g" when complete+scale)   Done hero "40.2 g" (time without a scale)
//   targetDuration_1 / targetWeight_2              ruler target figure "40 g" / "30 s"
//   targetTemp_1 ("93 °C")                         left arc index at the brew temperature (spec: no text)
//   stepLabel (phase_type) + phaseLabel (name)     phase line, phase type as the fallback name
//   phaseProgress ("12.3s / 20.0s")                "Phase 2 of 2, 9 bar" (spec 4.6), hidden when finished
//   brewBar (elapsed_percentage)                   ruler (weight / target, or time), fully lit when complete
//   chartView: currentDuration_1, phaseLabel_1      elapsed pair and phase line of the chart view
//   shotChart                                       ShotChart on the AnitaUI-owned ShotRecorder
//   chartLegendPressure / Flow ("↑"/"Ø" when done)  legend figures: live, then peak pressure / average flow
//   chartLegendWeight / processVolume_1            legend weight (hidden without a scale), final weight
//   chartLegendTemp                                dropped by spec 4.8 (the left arc shows temperature)
//   phaseProgressChart                             dropped by spec 4.8 (the chart and phase line carry it)
//   gesture swipe up (onScreenSwipe -> menu)       only once the shot is finished (the menu action stops it)
#include "ScreenKit.h"

#include <algorithm>
#include <cstring>

namespace anita {

namespace {

// The digit-only fonts start their text box at the top of the tallest digit, while the mockups use a CSS line
// box: the digit numerals are moved down so their baselines land where the mockups put them (measured against
// screen-06/07/08 and the sim).
constexpr lv_coord_t HERO_NUDGE = 14;
constexpr lv_coord_t PAIR_NUDGE = 12;

// Progress / done view (spec 4.6, 4.7).
constexpr lv_coord_t TITLE_TOP = 78;
constexpr lv_coord_t TITLE_MAX_W = 300;
constexpr lv_coord_t PAIR_TOP = 140 + PAIR_NUDGE;
constexpr lv_coord_t HERO_TOP = 126 + HERO_NUDGE;
constexpr lv_coord_t PAIR_MAX_W = 340; // wider than this, the weight drops its unit
constexpr lv_coord_t PAIR_LIMIT_W = 380; // still wider (three-digit time and weight), the time drops its unit too
constexpr lv_coord_t RULER_X1 = 120;
constexpr lv_coord_t RULER_X2 = 360;
constexpr lv_coord_t RULER_Y = 284;
constexpr lv_coord_t TARGET_LEFT = 378;
constexpr lv_coord_t TARGET_TOP = 270;     // figure baseline on 294, as in the mockup
constexpr lv_coord_t PROGRESS_TOP = 316;
constexpr lv_coord_t PROGRESS_MAX_W = 320;
constexpr lv_coord_t SUMMARY_BASELINE = 322; // "In 31 s, ..." (label text top 304, figures top 298)
constexpr lv_coord_t CONTROL_Y = 392;

// Chart view (spec 4.8).
constexpr lv_coord_t CHART_ELAPSED_TOP = 58 + PAIR_NUDGE;
constexpr lv_coord_t CHART_PHASE_TOP = 152;
constexpr lv_coord_t CHART_PHASE_MAX_W = 320;
constexpr lv_coord_t CHART_X1 = 104;
constexpr lv_coord_t CHART_Y1 = 190;
constexpr lv_coord_t CHART_X2 = 376;
constexpr lv_coord_t CHART_Y2 = 298;
constexpr lv_coord_t LEGEND_BASELINE = 340;
constexpr lv_coord_t LEGEND_GAP = 24;
constexpr lv_coord_t CHART_CONTROL_Y = 400;
constexpr lv_coord_t CHART_CONTROL_D = 68;

// Pair geometry, as Numeral / Pair lay it out (0.14 em of the unit font between a number and its unit, 0.32 em
// around a 2 px separator at 92 px).
constexpr lv_coord_t PAIR_EM = 92;
constexpr lv_coord_t PAIR_SEPARATOR_SPACE = 2 * ((PAIR_EM * 32 + 50) / 100) + 2;

constexpr lv_coord_t SENTENCE_UNIT_GAP = 3; // figure to its unit inside a label sentence

const char *const DONE_CHART_TEXT = "Done, peak pressure and average flow";
const char *const CALIBRATING_TEXT = "Weighing the last drops";

lv_coord_t textWidth(const lv_font_t *font, const char *text) {
    if (text == nullptr || text[0] == '\0')
        return 0;
    lv_point_t size;
    lv_txt_get_size(&size, text, font, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
    return size.x;
}

// Distance from the top of a label's text box to its baseline.
lv_coord_t ascent(const lv_font_t *font) { return font->line_height - font->base_line; }

// Width of one side of the live pair ("32" + gap + "s").
lv_coord_t pairSideWidth(const char *value, const char *unit) {
    const lv_coord_t wu = textWidth(theme::FONT_UNIT, unit);
    return textWidth(theme::FONT_PAIR, value) + (wu > 0 ? unitGap(theme::FONT_UNIT) : 0) + wu;
}

// "9" for 9.0, "8.5" otherwise.
const char *fmtCompact(char *buf, size_t len, float value) {
    const float rounded = roundf(value);
    if (fabsf(value - rounded) < 0.05f)
        snprintf(buf, len, "%.0f", static_cast<double>(rounded));
    else
        snprintf(buf, len, "%.1f", static_cast<double>(value));
    return buf;
}

lv_obj_t *fullBox(lv_obj_t *parent) {
    lv_obj_t *obj = theme::box(parent);
    lv_obj_set_pos(obj, 0, 0);
    lv_obj_set_size(obj, theme::SCREEN_SIZE, theme::SCREEN_SIZE);
    return obj;
}

// Full-width box covering only rows top..top+height: showing or hiding it redraws those rows, not the screen.
lv_obj_t *rowBox(lv_obj_t *parent, lv_coord_t top, lv_coord_t height) {
    lv_obj_t *obj = theme::box(parent);
    lv_obj_set_pos(obj, 0, top);
    lv_obj_set_size(obj, theme::SCREEN_SIZE, height);
    return obj;
}

// Margin around the rows of the live pair (the separator sits inside its numerals' text boxes).
constexpr lv_coord_t PAIR_BOX_MARGIN = 4;

// A centred label sentence with Fraunces figures and haze units on one baseline (spec 4.7 summary: label with
// figure numbers). Fixed slots: text, figure, unit, text, figure, unit, text; empty slots are hidden. A text
// slot starting with "," or "." sits right after the previous slot, any other slot is one space away (a unit
// follows its figure at 3 px). Relaid out only when a text changes.
class Sentence {
  public:
    static constexpr int SLOTS = 7;

    void create(lv_obj_t *parent, lv_coord_t baseline) {
        const theme::Styles &s = theme::styles();
        // Only the sentence's rows, from the highest ascent to the lowest descent of its two fonts.
        const lv_coord_t above = LV_MAX(ascent(theme::FONT_FIGURE), ascent(theme::FONT_LABEL)) + 2;
        const lv_coord_t below = LV_MAX(theme::FONT_FIGURE->base_line, theme::FONT_LABEL->base_line) + 2;
        boxTop_ = baseline - above;
        box_ = rowBox(parent, boxTop_, above + below);
        baseline_ = baseline;
        for (int i = 0; i < SLOTS; i++) {
            const Kind k = kindOf(i);
            slots_[i] = theme::label(box_, k == Kind::Figure ? &s.figure : &s.label, "");
            if (k == Kind::Unit)
                lv_obj_set_style_text_color(slots_[i], theme::HAZE, LV_PART_MAIN);
            lv_obj_add_flag(slots_[i], LV_OBJ_FLAG_HIDDEN);
        }
    }

    // texts has SLOTS entries; null or "" hides a slot.
    void set(const char *const *texts) {
        bool changed = false;
        for (int i = 0; i < SLOTS; i++) {
            const char *text = texts[i] != nullptr ? texts[i] : "";
            if (strcmp(lv_label_get_text(slots_[i]), text) != 0) {
                lv_label_set_text(slots_[i], text);
                changed = true;
            }
        }
        if (changed)
            layout();
    }

    void setVisible(bool visible) { theme::setVisible(box_, visible); }

  private:
    enum class Kind : uint8_t { Text, Figure, Unit };

    static Kind kindOf(int i) { return i % 3 == 0 ? Kind::Text : i % 3 == 1 ? Kind::Figure : Kind::Unit; }

    void layout() {
        const lv_coord_t space = lv_font_get_glyph_width(theme::FONT_LABEL, ' ', 0);
        lv_coord_t widths[SLOTS];
        lv_coord_t gaps[SLOTS];
        lv_coord_t total = 0;
        bool any = false;
        for (int i = 0; i < SLOTS; i++) {
            const char *text = lv_label_get_text(slots_[i]);
            widths[i] = -1;
            gaps[i] = 0;
            if (text == nullptr || text[0] == '\0')
                continue;
            widths[i] = textWidth(lv_obj_get_style_text_font(slots_[i], LV_PART_MAIN), text);
            if (any)
                gaps[i] = kindOf(i) == Kind::Unit ? SENTENCE_UNIT_GAP : (text[0] == ',' || text[0] == '.') ? 0 : space;
            total += gaps[i] + widths[i];
            any = true;
        }
        lv_coord_t x = theme::CENTER - total / 2;
        for (int i = 0; i < SLOTS; i++) {
            if (widths[i] < 0) {
                theme::setVisible(slots_[i], false);
                continue;
            }
            x += gaps[i];
            const lv_font_t *font = lv_obj_get_style_text_font(slots_[i], LV_PART_MAIN);
            lv_obj_set_pos(slots_[i], x, baseline_ - ascent(font) - boxTop_);
            theme::setVisible(slots_[i], true);
            x += widths[i];
        }
    }

    lv_obj_t *box_ = nullptr;
    lv_obj_t *slots_[SLOTS] = {};
    lv_coord_t baseline_ = 0;
    lv_coord_t boxTop_ = 0;
};

// Phase line: the phase name, the phase type while it has none, "Done" once complete.
const char *titleText(const BrewVM &b, bool finished) {
    if (b.complete)
        return "Done";
    if (finished)
        return strcmp(b.phaseName, "Calibrating") == 0 ? CALIBRATING_TEXT : "Done";
    if (b.phaseName[0] != '\0')
        return b.phaseName;
    return b.phaseIsBrew ? "Brew" : "Pre-infusion";
}

class StatusScreen : public Screen {
  public:
    void create(lv_obj_t *root, const ViewModel &vm) override {
        (void)vm; // AnitaUI calls update(vm) right after create
        const theme::Styles &s = theme::styles();

        // ---- Progress / done view ----
        progressView = fullBox(root);
        title = theme::label(progressView, &s.state, "", TITLE_MAX_W);
        theme::placeCentered(title, TITLE_TOP);
        // Rows of the pair numerals (value and unit share a baseline; the unit's descent can reach lower).
        const lv_coord_t pairH = LV_MAX(theme::FONT_PAIR->line_height,
                                        ascent(theme::FONT_PAIR) - ascent(theme::FONT_UNIT) + theme::FONT_UNIT->line_height);
        pairBox = rowBox(progressView, PAIR_TOP - PAIR_BOX_MARGIN, pairH + 2 * PAIR_BOX_MARGIN);
        pair.create(pairBox, PAIR_BOX_MARGIN);
        hero.create(progressView, &s.hero, &s.unit, theme::CENTER, HERO_TOP);
        ruler.create(progressView, RULER_X1, RULER_X2, RULER_Y);
        target.create(progressView, &s.figure, &s.label, TARGET_LEFT, TARGET_TOP);
        lv_obj_set_style_text_color(target.unitLabel(), theme::HAZE, LV_PART_MAIN);
        progress = theme::label(progressView, &s.label, "", PROGRESS_MAX_W);
        theme::placeCentered(progress, PROGRESS_TOP);
        summary.create(progressView, SUMMARY_BASELINE);
        stop.create(progressView, ActionCircle::Kind::Primary, theme::CENTER, CONTROL_Y, Glyph::Stop, nullptr,
                    actions::brewCancel);

        // ---- Chart view ----
        chartView = fullBox(root);
        elapsed.create(chartView, &s.pair, &s.unit, theme::CENTER, CHART_ELAPSED_TOP);
        chartPhase = theme::label(chartView, &s.label, "", CHART_PHASE_MAX_W);
        theme::placeCentered(chartPhase, CHART_PHASE_TOP);
        chart.create(chartView, CHART_X1, CHART_Y1, CHART_X2, CHART_Y2);
        chart.setRecorder(ctx_ != nullptr ? ctx_->shots : nullptr);
        const lv_coord_t legendTop = LEGEND_BASELINE - ascent(theme::FONT_FIGURE);
        for (Numeral &n : legend) {
            n.create(chartView, &s.figure, &s.label, theme::CENTER, legendTop);
            lv_obj_set_style_text_color(n.unitLabel(), theme::HAZE, LV_PART_MAIN);
        }
        legend[2].setColor(theme::INK); // weight is the ink trace
        chartStop.create(chartView, ActionCircle::Kind::Primary, theme::CENTER, CHART_CONTROL_Y, Glyph::Stop, nullptr,
                         actions::brewCancel, -1, CHART_CONTROL_D);
    }

    void update(const ViewModel &vm) override {
        const bool chartMode = vm.ui.chartMode;
        // Finished: complete, or the pump stopped and the last drops are being weighed. A cleared process
        // (brew:clear moves to Brew on the next render) keeps the brewing layout.
        const bool finished = vm.brew.valid && (vm.brew.complete || !vm.brew.active);
        theme::setVisible(progressView, !chartMode);
        theme::setVisible(chartView, chartMode);
        if (chartMode)
            updateChart(vm, finished);
        else
            updateProgress(vm, finished);
    }

    void updateArcs(const ViewModel &vm, SideArcs &arcs) override {
        arcs.temperature.setMode(SideScale::Mode::Ok);
        arcs.temperature.setValue(vm.boiler.currentTemp);
        arcs.temperature.setSetpoint(vm.boiler.targetTemp);
        // Both ok while brewing, index at the running phase's target; after the shot the value is empty and the
        // index goes (spec 4.7: no stray sliver at the bottom right).
        arcs.pressure.setMode(SideScale::Mode::Ok);
        const bool live = vm.brew.active && !vm.brew.complete;
        arcs.pressure.setValue(live ? vm.boiler.currentPressure : 0.0f);
        arcs.pressure.setSetpoint(live && vm.brew.phaseTargetPressure > 0.0f ? vm.brew.phaseTargetPressure : NAN);
    }

    // Swipe up only after the shot (the menu action stops the machine).
    bool swipeUpOpensMenu(const ViewModel &vm) const override { return vm.brew.complete || !vm.brew.active; }

  private:
    void updateProgress(const ViewModel &vm, bool finished) {
        const BrewVM &b = vm.brew;
        // Flushes and other utility processes have no yield worth showing.
        const bool scale = vm.system.volumetricAvailable && !b.isUtility;
        char secs[12];
        char weight[16];
        snprintf(secs, sizeof(secs), "%u", static_cast<unsigned>(b.elapsedMs / 1000));
        const float grams = std::max(0.0f, b.currentWeight);

        theme::setText(title, titleText(b, finished));

        if (finished) {
            // Done (spec 4.7): the yield alone at 112, or the final time without a scale.
            theme::setVisible(pairBox, false);
            if (scale)
                hero.set(fmtNum(weight, sizeof(weight), grams, 1), "g");
            else
                hero.set(secs, "s");
            hero.setVisible(true);
            ruler.setProgress(b.complete ? 1.0f : b.progress);
            target.setVisible(false);
            theme::setVisible(progress, false);
            updateSummary(vm, scale);
            summary.setVisible(true);
            stop.setGlyph(Glyph::Check);
        } else {
            // Brewing (spec 4.6): live pair, integer weight; time alone in hero 112 without a scale.
            if (scale) {
                snprintf(weight, sizeof(weight), "%.0f", static_cast<double>(grams));
                const char *timeUnit = "s";
                const char *weightUnit = "g";
                const lv_coord_t full = pairSideWidth(secs, "s") + PAIR_SEPARATOR_SPACE + pairSideWidth(weight, "g");
                if (full > PAIR_MAX_W) {
                    weightUnit = "";
                    if (pairSideWidth(secs, "s") + PAIR_SEPARATOR_SPACE + pairSideWidth(weight, "") > PAIR_LIMIT_W)
                        timeUnit = "";
                }
                pair.set(secs, timeUnit, weight, weightUnit);
                hero.setVisible(false);
                theme::setVisible(pairBox, true);
            } else {
                hero.set(secs, "s");
                theme::setVisible(pairBox, false);
                hero.setVisible(true);
            }
            ruler.setProgress(b.progress);
            updateTarget(b);
            char text[48];
            phaseProgressText(text, sizeof(text), b);
            theme::setText(progress, text);
            theme::setVisible(progress, text[0] != '\0');
            summary.setVisible(false);
            stop.setGlyph(Glyph::Stop);
        }
        ruler.setPhaseMark(b.phaseStartFraction);
    }

    // Ruler target figure right of the rust end: "40 g" when the shot stops by weight, else "30 s".
    void updateTarget(const BrewVM &b) {
        char value[12];
        const bool byWeight = b.volumetric && b.targetWeight > 0.0f;
        const bool byTime = !byWeight && b.targetTimeS > 0.0f;
        ruler.setTargetEnd(byWeight || byTime);
        if (!byWeight && !byTime) {
            target.setVisible(false);
            return;
        }
        target.set(fmtCompact(value, sizeof(value), byWeight ? b.targetWeight : b.targetTimeS), byWeight ? "g" : "s");
        if (target.width() != targetWidth) {
            targetWidth = target.width();
            target.setPos(TARGET_LEFT + targetWidth / 2, TARGET_TOP);
        }
        target.setVisible(true);
    }

    // "Phase 2 of 2, 9 bar"; one-phase profiles read "Target 9 bar"; empty when there is nothing to say.
    static void phaseProgressText(char *buf, size_t len, const BrewVM &b) {
        char bar[12];
        const bool pressure = b.phaseTargetPressure > 0.0f;
        fmtCompact(bar, sizeof(bar), b.phaseTargetPressure);
        if (b.phaseCount > 1 && pressure)
            snprintf(buf, len, "Phase %d of %d, %s bar", b.phaseIndex + 1, b.phaseCount, bar);
        else if (b.phaseCount > 1)
            snprintf(buf, len, "Phase %d of %d", b.phaseIndex + 1, b.phaseCount);
        else if (pressure)
            snprintf(buf, len, "Target %s bar", bar);
        else if (len > 0)
            buf[0] = '\0';
    }

    // "In 31 s, from 18.0 g, ratio 1 : 2.2" (dose part only when known). Without a scale the hero is the time,
    // so the sentence gives the peak pressure instead ("Peak 9.1 bar") when a pressure sensor exists.
    void updateSummary(const ViewModel &vm, bool scale) {
        const BrewVM &b = vm.brew;
        char secs[12];
        char dose[12];
        char ratio[32];
        char peak[12];
        const char *parts[Sentence::SLOTS] = {"", "", "", "", "", "", ""};
        if (scale) {
            snprintf(secs, sizeof(secs), "%u", static_cast<unsigned>(b.elapsedMs / 1000));
            parts[0] = "In";
            parts[1] = secs;
            parts[2] = "s";
            if (b.dose > 0.0f) {
                parts[3] = ", from";
                parts[4] = fmtNum(dose, sizeof(dose), b.dose, 1);
                parts[5] = "g";
                if (b.currentWeight > 0.0f) {
                    snprintf(ratio, sizeof(ratio), ", ratio 1 : %.1f", static_cast<double>(b.currentWeight / b.dose));
                    parts[6] = ratio;
                }
            }
        } else if (vm.system.pressureAvailable && b.shotMaxPressure > 0.0f) {
            parts[0] = "Peak";
            parts[1] = fmtNum(peak, sizeof(peak), b.shotMaxPressure, 1);
            parts[2] = "bar";
        }
        summary.set(parts);
    }

    void updateChart(const ViewModel &vm, bool finished) {
        const BrewVM &b = vm.brew;
        char secs[12];
        snprintf(secs, sizeof(secs), "%u", static_cast<unsigned>(b.elapsedMs / 1000));
        elapsed.set(secs, "s");

        const char *phase = titleText(b, finished);
        if (finished && phase != CALIBRATING_TEXT)
            phase = DONE_CHART_TEXT;
        theme::setText(chartPhase, phase);

        // Live figures while brewing; afterwards peak pressure and average flow (the old "↑" / "Ø" legend).
        char pressure[12];
        char flow[12];
        char weight[12];
        fmtNum(pressure, sizeof(pressure), std::max(0.0f, finished ? b.shotMaxPressure : vm.boiler.currentPressure), 1);
        fmtNum(flow, sizeof(flow), std::max(0.0f, finished ? b.shotAvgFlow : vm.boiler.currentFlow), 1);
        legend[0].set(pressure, "bar");
        legend[1].set(flow, "g/s");
        const bool scale = vm.system.volumetricAvailable;
        if (scale)
            legend[2].set(fmtNum(weight, sizeof(weight), std::max(0.0f, b.currentWeight), 1), "g");
        legend[2].setVisible(scale);
        layoutLegend(scale ? 3 : 2);

        chart.setWeightVisible(scale);
        chart.refresh();
        chartStop.setGlyph(finished ? Glyph::Check : Glyph::Stop);
    }

    // Centres the shown legend figures as a group, 24 px apart. Only moves them when a width changes.
    void layoutLegend(int count) {
        bool changed = count != legendCount;
        for (int i = 0; i < count; i++)
            changed = changed || legend[i].width() != legendWidth[i];
        if (!changed)
            return;
        legendCount = count;
        lv_coord_t total = LEGEND_GAP * (count - 1);
        for (int i = 0; i < count; i++) {
            legendWidth[i] = legend[i].width();
            total += legendWidth[i];
        }
        const lv_coord_t top = LEGEND_BASELINE - ascent(theme::FONT_FIGURE);
        lv_coord_t x = theme::CENTER - total / 2;
        for (int i = 0; i < count; i++) {
            legend[i].setPos(x + legendWidth[i] / 2, top);
            x += legendWidth[i] + LEGEND_GAP;
        }
    }

    // Progress / done view.
    lv_obj_t *progressView = nullptr;
    lv_obj_t *title = nullptr;
    lv_obj_t *pairBox = nullptr; // holds the pair, so hiding it never fights Pair's own layout
    Pair pair;
    Numeral hero;   // time alone (no scale) while brewing, final yield or time when done
    Ruler ruler;
    Numeral target; // ruler target figure
    lv_coord_t targetWidth = -1;
    lv_obj_t *progress = nullptr;
    Sentence summary;
    ActionCircle stop;

    // Chart view.
    lv_obj_t *chartView = nullptr;
    Numeral elapsed;
    lv_obj_t *chartPhase = nullptr;
    ShotChart chart;
    Numeral legend[3]; // pressure, flow, weight
    lv_coord_t legendWidth[3] = {-1, -1, -1};
    int legendCount = 0;
    ActionCircle chartStop;
};

} // namespace

std::unique_ptr<Screen> makeStatusScreen() { return std::unique_ptr<Screen>(new StatusScreen()); }

} // namespace anita
