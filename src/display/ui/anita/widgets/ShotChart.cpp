#include "ShotChart.h"

#include "../theme.h"
#include <algorithm>
#include <cmath>

namespace anita {

namespace {

constexpr lv_coord_t MARGIN = 10;         // object reaches past the plot for ticks and line caps
constexpr float MIN_SPAN_S = 36.0f;
constexpr float PRESSURE_MAX = 12.0f;     // bar
constexpr float FLOW_MAX = 4.0f;          // g/s
constexpr float WEIGHT_DEFAULT_MAX = 50.0f;
constexpr lv_coord_t PRESSURE_WIDTH = 3;  // spec 2.5 px
constexpr lv_coord_t FLOW_WIDTH = 2;
constexpr lv_coord_t WEIGHT_WIDTH = 3;    // spec 2.5 px
constexpr lv_coord_t DECIMATE_PX = 2;
constexpr lv_coord_t LINE_MARGIN = 4; // round caps of the 3 px lines plus anti-aliasing

} // namespace

void ShotChart::create(lv_obj_t *parent, lv_coord_t x1, lv_coord_t y1, lv_coord_t x2, lv_coord_t y2) {
    obj_ = theme::box(parent);
    lv_obj_set_pos(obj_, x1 - MARGIN, y1 - MARGIN);
    lv_obj_set_size(obj_, x2 - x1 + 2 * MARGIN, y2 - y1 + 2 * MARGIN);
    lv_obj_add_event_cb(obj_, drawCb, LV_EVENT_DRAW_MAIN, this);
}

void ShotChart::setRecorder(const ShotRecorder *recorder) {
    recorder_ = recorder;
    drawnGeneration_ = UINT32_MAX;
    refresh();
}

void ShotChart::setWeightVisible(bool visible) {
    if (visible == weight_)
        return;
    weight_ = visible;
    lv_obj_invalidate(obj_);
}

float ShotChart::spanFor(int count) const {
    const float elapsed = count * ShotRecorder::INTERVAL_MS / 1000.0f;
    float span = std::max(MIN_SPAN_S, recorder_ != nullptr ? recorder_->profileTimeS() : 0.0f);
    while (elapsed > span)
        span += 10.0f;
    return span;
}

void ShotChart::refresh() {
    const uint32_t gen = recorder_ != nullptr ? recorder_->generation() : 0;
    if (gen == drawnGeneration_)
        return;
    drawnGeneration_ = gen;

    const int n = recorder_ != nullptr ? recorder_->count() : 0;
    const int previous = count_;
    if (n < previous)
        weightPeak_ = 0.0f; // a new shot
    for (int i = n < previous ? 0 : previous; i < n; i++) {
        const float wgt = recorder_->at(i).weight;
        if (!std::isnan(wgt))
            weightPeak_ = std::max(weightPeak_, wgt);
    }
    const float base = recorder_ != nullptr && recorder_->targetWeight() > 0.0f ? recorder_->targetWeight() * 1.1f
                                                                                : WEIGHT_DEFAULT_MAX;
    const float span = spanFor(n);
    const float weightMax = std::max(base, weightPeak_);
    const bool rescaled = span != span_ || weightMax != weightMax_;
    count_ = n;
    span_ = span;
    weightMax_ = weightMax;

    if (rescaled || previous < 2 || n < previous) {
        lv_obj_invalidate(obj_);
        return;
    }
    if (n == previous)
        return;
    // Only the strip that changed: from the anchor before the previous last point (decimation may have kept
    // the previous last point only because it was last; the anchor before it is less than DECIMATE_PX to its
    // left) to the new last point, over the full height.
    lv_area_t a;
    lv_obj_get_coords(obj_, &a);
    const lv_coord_t x1 = a.x1 + MARGIN;
    const lv_coord_t w = a.x2 - MARGIN - x1;
    auto xOf = [&](int i) {
        return static_cast<lv_coord_t>(x1 + w * (i * ShotRecorder::INTERVAL_MS / 1000.0f) / span);
    };
    const lv_area_t strip = {static_cast<lv_coord_t>(xOf(previous - 1) - DECIMATE_PX - LINE_MARGIN), a.y1,
                             static_cast<lv_coord_t>(xOf(n - 1) + LINE_MARGIN), a.y2};
    lv_obj_invalidate_area(obj_, &strip);
}

void ShotChart::drawCb(lv_event_t *e) {
    static_cast<ShotChart *>(lv_event_get_user_data(e))->draw(lv_event_get_draw_ctx(e));
}

void ShotChart::draw(lv_draw_ctx_t *ctx) {
    lv_area_t a;
    lv_obj_get_coords(obj_, &a);
    const lv_coord_t x1 = a.x1 + MARGIN;
    const lv_coord_t x2 = a.x2 - MARGIN;
    const lv_coord_t y1 = a.y1 + MARGIN;
    const lv_coord_t y2 = a.y2 - MARGIN; // baseline
    const lv_coord_t w = x2 - x1;
    const lv_coord_t h = y2 - y1;

    const int n = recorder_ != nullptr ? std::min(count_, recorder_->count()) : 0;
    const float span = span_ > 0.0f ? span_ : spanFor(n);

    lv_draw_rect_dsc_t rect;
    lv_draw_rect_dsc_init(&rect);
    rect.bg_opa = LV_OPA_COVER;

    // Baseline.
    rect.bg_color = theme::GRAD;
    lv_area_t r = {x1, static_cast<lv_coord_t>(y2 - 1), x2, y2};
    lv_draw_rect(ctx, &rect, &r);
    // x ticks every 10 s, 6 px below; y ticks at 3/6/9/12 bar, 6 px left.
    rect.bg_color = theme::SCALE;
    for (float t = 10.0f; t < span; t += 10.0f) {
        const auto x = static_cast<lv_coord_t>(x1 + w * t / span);
        r = {static_cast<lv_coord_t>(x - 1), static_cast<lv_coord_t>(y2 + 2), x, static_cast<lv_coord_t>(y2 + 7)};
        lv_draw_rect(ctx, &rect, &r);
    }
    for (int bar = 3; bar <= 12; bar += 3) {
        const auto y = static_cast<lv_coord_t>(y2 - h * bar / PRESSURE_MAX);
        r = {static_cast<lv_coord_t>(x1 - 8), static_cast<lv_coord_t>(y - 1), static_cast<lv_coord_t>(x1 - 3), y};
        lv_draw_rect(ctx, &rect, &r);
    }
    if (n < 2)
        return;

    const float weightMax = weightMax_ > 0.0f ? weightMax_ : WEIGHT_DEFAULT_MAX;

    struct Series {
        lv_color_t color;
        lv_coord_t width;
        float max;
        int field;
    };
    const Series series[] = {{theme::SCALE, FLOW_WIDTH, FLOW_MAX, 1},
                             {theme::ROAST, PRESSURE_WIDTH, PRESSURE_MAX, 0},
                             {theme::INK, WEIGHT_WIDTH, weightMax, 2}};
    lv_draw_line_dsc_t line;
    lv_draw_line_dsc_init(&line);
    line.round_start = 1;
    line.round_end = 1;
    for (const Series &s : series) {
        if (s.field == 2 && !weight_)
            continue;
        line.color = s.color;
        line.width = s.width;
        bool havePrev = false;
        lv_point_t prev = {0, 0};
        for (int i = 0; i < n; i++) {
            const ShotSample &sample = recorder_->at(i);
            const float v = s.field == 0 ? sample.pressure : s.field == 1 ? sample.flow : sample.weight;
            if (std::isnan(v)) {
                havePrev = false;
                continue;
            }
            const float t = i * ShotRecorder::INTERVAL_MS / 1000.0f;
            const float f = std::max(0.0f, std::min(1.0f, v / s.max));
            const lv_point_t p = {static_cast<lv_coord_t>(x1 + w * t / span), static_cast<lv_coord_t>(y2 - 1 - (h - 1) * f)};
            if (havePrev && p.x - prev.x < DECIMATE_PX && i != n - 1)
                continue;
            if (havePrev)
                lv_draw_line(ctx, &line, &prev, &p);
            prev = p;
            havePrev = true;
        }
    }
}

} // namespace anita
