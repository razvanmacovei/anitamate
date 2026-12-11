#include "PressureGraph.h"

#include "../theme.h"
#include "Paint.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace anita {

namespace {

constexpr lv_coord_t MARGIN = 32;    // the object reaches past the plot for the labels, the dot and the line caps
constexpr float P_MAX = 10.0f;       // bar at the top of the plot (prototype Y = p / 10)
constexpr float LINE_W = 2.5f;
constexpr int FILL_STEP = 2;         // px between fill columns
constexpr int DASH_ON = 3, DASH_OFF = 5;
constexpr int DECIMATE_PX = 2;
constexpr float WINDOW_LO = 0.85f, WINDOW_HI = 1.1f; // the good time window, as the shot screen's zones

} // namespace

void PressureGraph::create(lv_obj_t *parent, lv_coord_t x1, lv_coord_t y1, lv_coord_t x2, lv_coord_t y2, Mode mode) {
    mode_ = mode;
    obj_ = theme::box(parent);
    lv_obj_set_pos(obj_, x1 - MARGIN, y1 - MARGIN);
    lv_obj_set_size(obj_, x2 - x1 + 2 * MARGIN, y2 - y1 + 2 * MARGIN);
    lv_obj_add_event_cb(obj_, drawCb, LV_EVENT_DRAW_MAIN, this);
}

void PressureGraph::setProfile(const ProfileVM &profile) {
    const int n = std::min(profile.curvePoints, VM_PROFILE_CURVE_POINTS);
    bool same = n == n_ && strncmp(id_, profile.id, sizeof id_) == 0 && expected_ == profile.expectedS;
    for (int i = 0; same && i < n; i++)
        same = t_[i] == profile.curveT[i] && p_[i] == profile.curveP[i];
    if (same)
        return;
    n_ = n;
    for (int i = 0; i < n; i++) {
        t_[i] = profile.curveT[i];
        p_[i] = profile.curveP[i];
    }
    strncpy(id_, profile.id, sizeof id_ - 1);
    id_[sizeof id_ - 1] = '\0';
    expected_ = profile.expectedS > 0 ? profile.expectedS : 30;
    peakP_ = profile.peakP;
    peakT_ = profile.peakT;
    span_ = span();
    lv_obj_invalidate(obj_);
}

void PressureGraph::setShot(const ShotRecorder *recorder, bool running) {
    recorder_ = recorder;
    const uint32_t gen = recorder != nullptr ? recorder->generation() : 0;
    if (gen == drawnGen_ && running == running_)
        return;
    drawnGen_ = gen;
    const int previous = count_;
    count_ = recorder != nullptr ? recorder->count() : 0;
    const bool wasRunning = running_;
    running_ = running;
    const float s = span();
    if (s != span_ || count_ < previous || previous < 2 || wasRunning != running) {
        span_ = s;
        lv_obj_invalidate(obj_);
        return;
    }
    if (count_ == previous)
        return;
    // only the strip that changed, with room for the head dot and the line caps
    lv_area_t a;
    lv_obj_get_coords(obj_, &a);
    const float x1 = a.x1 + MARGIN, w = a.x2 - MARGIN - x1;
    auto xOf = [&](int i) { return x1 + w * (i * ShotRecorder::INTERVAL_MS / 1000.0f) / span_; };
    const lv_area_t strip = {static_cast<lv_coord_t>(xOf(previous - 1) - DECIMATE_PX - 8), a.y1,
                             static_cast<lv_coord_t>(xOf(count_ - 1) + 8), a.y2};
    lv_obj_invalidate_area(obj_, &strip);
}

void PressureGraph::setOpa(float k) {
    if (fabsf(k - opa_) < 0.01f)
        return;
    opa_ = k;
    lv_obj_set_style_opa(obj_, theme::opa(k), LV_PART_MAIN);
}

void PressureGraph::setVisible(bool v) { theme::setVisible(obj_, v); }

float PressureGraph::span() const {
    float s = expected_;
    if (mode_ == Mode::Shot && recorder_ != nullptr)
        s = std::max(s, recorder_->count() * ShotRecorder::INTERVAL_MS / 1000.0f + 2.0f);
    return s;
}

// The profile's pressure at t: linear between the curve's points.
float PressureGraph::pAt(float t) const {
    if (n_ == 0)
        return 0;
    if (t <= t_[0])
        return p_[0];
    for (int i = 1; i < n_; i++)
        if (t <= t_[i]) {
            const float dt = t_[i] - t_[i - 1];
            return dt <= 0 ? p_[i] : p_[i - 1] + (p_[i] - p_[i - 1]) * (t - t_[i - 1]) / dt;
        }
    return p_[n_ - 1];
}

void PressureGraph::drawCb(lv_event_t *e) {
    static_cast<PressureGraph *>(lv_event_get_user_data(e))->draw(lv_event_get_draw_ctx(e));
}

void PressureGraph::draw(lv_draw_ctx_t *ctx) {
    lv_area_t a;
    lv_obj_get_coords(obj_, &a);
    const float x1 = a.x1 + MARGIN, x2 = a.x2 - MARGIN, y1 = a.y1 + MARGIN, y2 = a.y2 - MARGIN;
    const float w = x2 - x1, h = y2 - y1, span = span_ > 0 ? span_ : 30;
    auto X = [&](float t) { return x1 + w * t / span; };
    const float pMax = std::max(P_MAX, peakP_ * 1.15f); // an 11 bar peak stays inside, its label clear of the name
    auto Y = [&](float p) { return y2 - h * std::max(0.0f, std::min(1.1f, p / pMax)); };

    lv_draw_rect_dsc_t rect;
    lv_draw_rect_dsc_init(&rect);
    rect.bg_color = theme::CREAM;
    rect.bg_opa = theme::opa(0.25f);
    lv_area_t r = {static_cast<lv_coord_t>(x1), static_cast<lv_coord_t>(y2), static_cast<lv_coord_t>(x2),
                   static_cast<lv_coord_t>(y2)};
    lv_draw_rect(ctx, &rect, &r);

    lv_draw_label_dsc_t text;
    lv_draw_label_dsc_init(&text);
    text.font = theme::FONT_N16;
    text.color = theme::LATTE;
    char buf[16];

    if (mode_ == Mode::Profile) {
        // the soft fill, then the curve
        rect.bg_color = theme::HONEY;
        rect.bg_opa = theme::opa(0.14f);
        for (float x = x1; x <= x2; x += FILL_STEP) {
            const float y = Y(pAt((x - x1) / w * span));
            if (y >= y2 - 0.5f)
                continue;
            r = {static_cast<lv_coord_t>(x), static_cast<lv_coord_t>(y), static_cast<lv_coord_t>(x + FILL_STEP - 1),
                 static_cast<lv_coord_t>(y2 - 1)};
            lv_draw_rect(ctx, &rect, &r);
        }
        for (int i = 1; i < n_; i++)
            paintLine(ctx, X(t_[i - 1]), Y(p_[i - 1]), X(std::min(t_[i], span)), Y(p_[i]), LINE_W, theme::HONEY,
                      LV_OPA_COVER);
        if (peakP_ > 0.05f) {
            const float v = roundf(peakP_ * 10) / 10;
            snprintf(buf, sizeof buf, fabsf(v - roundf(v)) < 0.05f ? "%.0f bar" : "%.1f bar", static_cast<double>(v));
            const lv_coord_t tw = lv_txt_get_width(buf, strlen(buf), text.font, 0, LV_TEXT_FLAG_NONE);
            const float cx = std::min(x2 - tw / 2.0f, std::max(x1 + tw / 2.0f, X(peakT_)));
            const lv_area_t ta = {static_cast<lv_coord_t>(cx - tw / 2.0f - 1), static_cast<lv_coord_t>(Y(peakP_) - 30),
                                  static_cast<lv_coord_t>(cx + tw / 2.0f + 1), static_cast<lv_coord_t>(Y(peakP_) - 8)};
            lv_draw_label(ctx, &text, &ta, buf, nullptr);
        }
    } else {
        // the good window on the baseline
        rect.bg_color = theme::SAGE;
        rect.bg_opa = theme::opa(0.8f);
        r = {static_cast<lv_coord_t>(X(WINDOW_LO * expected_)), static_cast<lv_coord_t>(y2 - 1),
             static_cast<lv_coord_t>(X(std::min(WINDOW_HI * expected_, span))), static_cast<lv_coord_t>(y2 + 1)};
        lv_draw_rect(ctx, &rect, &r);
        // the target, faint and dashed
        float px = x1, py = Y(pAt(0));
        int run = 0;
        for (float x = x1 + 1; x <= x2; x += 1) {
            const float y = Y(pAt((x - x1) / w * span));
            if (run < DASH_ON)
                paintLine(ctx, px, py, x, y, 1.5f, theme::CREAM, theme::opa(0.3f));
            run = (run + 1) % (DASH_ON + DASH_OFF);
            px = x;
            py = y;
        }
        // the live pressure with its fill and, while it runs, the dot at its head
        const int n = recorder_ != nullptr ? std::min(count_, recorder_->count()) : 0;
        if (n >= 2) {
            rect.bg_color = theme::HONEY;
            rect.bg_opa = theme::opa(0.14f);
            bool have = false;
            float lx = 0, ly = 0;
            for (int i = 0; i < n; i++) {
                const float v = recorder_->at(i).pressure;
                if (std::isnan(v))
                    continue;
                const float x = X(i * ShotRecorder::INTERVAL_MS / 1000.0f), y = Y(v);
                if (have && x - lx < DECIMATE_PX && i != n - 1)
                    continue;
                if (have) {
                    for (float fx = lx; fx < x; fx += FILL_STEP) {
                        const float fy = ly + (y - ly) * (fx - lx) / std::max(1.0f, x - lx);
                        if (fy < y2 - 0.5f) {
                            r = {static_cast<lv_coord_t>(fx), static_cast<lv_coord_t>(fy),
                                 static_cast<lv_coord_t>(fx + FILL_STEP - 1), static_cast<lv_coord_t>(y2 - 1)};
                            lv_draw_rect(ctx, &rect, &r);
                        }
                    }
                    paintLine(ctx, lx, ly, x, y, LINE_W, theme::HONEY, LV_OPA_COVER);
                }
                lx = x;
                ly = y;
                have = true;
            }
            if (running_ && have)
                paintDisc(ctx, lx, ly, 4, theme::HONEY, LV_OPA_COVER);
        }
    }
    snprintf(buf, sizeof buf, "%d s", static_cast<int>(lroundf(span)));
    text.align = LV_TEXT_ALIGN_RIGHT;
    const lv_area_t ta = {static_cast<lv_coord_t>(x2 - 80), static_cast<lv_coord_t>(y2 + 6), static_cast<lv_coord_t>(x2),
                          static_cast<lv_coord_t>(y2 + 28)};
    lv_draw_label(ctx, &text, &ta, buf, nullptr);
}

} // namespace anita
