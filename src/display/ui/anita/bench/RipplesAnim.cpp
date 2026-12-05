// AnitaMate, brewing animation "Ripples" for LVGL 8.4 (ESP32-S3, RGB565, software renderer).
// Bench copy of docs/design/v2 anim-ripples-lvgl.cpp, only built by env:display-anim-bench. Changes: the
// cover check writes info->res directly (lv_event_set_cover_res cannot lift the base class's NOT_COVER, so
// the screen background was painted under the water), a runtime drop cap (maxRip_), and the bench adapter.
#ifdef ANITA_ANIM_BENCH
#ifdef ANIM_BENCH_FAST
#pragma GCC optimize("O3", "fast-math") // bench knob: does the compiler alone close the gap?
#endif
#include "BenchTypes.h"
// Port of anim-ripples.js: same geometry, same drip model, same integer hash, same element list.
//
//   RippleField f;  f.create(screen);           // once, before the overlay objects are created
//   f.update(state);                             // every 100 ms from the brewing screen's lv_timer
//   f.destroy();                                 // when the screen goes away
//
// The cream "water" (ripple discs, crests, pool, pool rim, goal ring, scrim, copper ground) is one
// full-screen object with a custom LV_EVENT_DRAW_MAIN that writes RGB565 spans straight into the
// draw buffer: each pixel is written once, no masks, no per-object bounding-box scans.
// The shot clock is a second, small custom-drawn box (lv_draw_arc + a dot, as SideArcs does; lv_arc
// is compiled out of the Anita UI). The v2 overlay (status, phase, pair, Stop, side arcs) sits above.

#include <lvgl.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>

namespace ripples {

enum class Phase : uint8_t { Preinfusion, Ramp, Extraction, LastDrops, Done };

struct State {
    float t;         // shot seconds, frozen at the stop
    float clock;     // monotonic seconds, keeps running after the stop so the last rings finish
    float grams;     // scale reading
    float target;    // target grams
    float winStart;  // time window, s
    float winEnd;
    float flow;      // smoothed g/s
    Phase phase;
    bool reduced;    // reduced motion: no travelling rings
};

// ---- geometry and tuning, identical to anim-ripples.js ----
static constexpr float CX = 240.f, CY = 214.f;  // pool centre
static constexpr float RT = 112.f;               // goal ring radius
static constexpr float R0 = 5.f, RMAX = 272.f, LIFE = 4.6f, JIT = 18.f;
static constexpr float FILL = 0.24f, CREST = 0.55f;
static constexpr int MAX_RIPPLES = 8;
static constexpr int MAX_ELEMS = 2 * MAX_RIPPLES + 4;
static constexpr int SCREEN = 480;
static constexpr int SCRIM_X = 240 - 170, SCRIM_Y = 400 - 85, SCRIM_W = 340, SCRIM_H = 170;

#ifdef RIPPLES_STATS   // host benchmark counters, compiled out on the device
struct Stats { uint64_t edgePx, spans, rowElems, written; } g_stats;
#define STAT(x) (g_stats.x++)
#define STATN(x, n) (g_stats.x += (n))
#else
#define STAT(x)
#define STATN(x, n)
#endif

static inline float clampf(float v, float a = 0.f, float b = 1.f) { return v < a ? a : (v > b ? b : v); }

// lowbias32: the same integer hash as the JS, so jitter and drop strength match the prototype.
static inline float hash01(uint32_t x) {
    x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16;
    return (float)(x >> 8) / 16777216.f;
}

struct Ripple { float born, amp, life, from; uint32_t id; };

// One cream annulus (ri == 0: a disc). L = -log2(1 - alpha) in 8.8 fixed point, so overlapping
// cream layers add: combined alpha = 1 - 2^(-sum L / 256), the same as SVG "cream over cream".
struct Elem { float cx, cy, ro, ri, ro2, ri2, inv2ro, inv2ri; int32_t L; };

class RippleField {
public:
    bool create(lv_obj_t *parent);
    void update(const State &s);
    void destroy();
    int maxRip_ = MAX_RIPPLES; // bench knob

private:
    static void eventCb(lv_event_t *e);
    static void clockCb(lv_event_t *e);
    void drawClock(lv_draw_ctx_t *ctx);
    void step(const State &s);
    void build(const State &s);
    void push(float cx, float cy, float ro, float ri, float alpha);
    void render(lv_draw_ctx_t *ctx);
    void rowElem(const Elem &e, float yc, int x0, int x1);
    inline void pixel(const Elem &e, int x, float dy2, int x0);
    void placeClock(const State &s);

    lv_obj_t *water_ = nullptr, *clock_ = nullptr;
    float span_ = 40.f, lo_ = 25.f, hi_ = 32.f, e_ = 0.f;   // clock in shot seconds
    Ripple rip_[MAX_RIPPLES];
    int nRip_ = 0;
    uint32_t nextId_ = 0;
    float acc_ = 0.f, lastClock_ = 0.f;
    bool seeded_ = false, wasDone_ = false, hadRipples_ = false;
    Elem el_[MAX_ELEMS];
    int nEl_ = 0;
    uint32_t sig_ = 0;
    lv_color_t lut_[4][512];   // combined alpha -> RGB565, four 2x2 ordered-dither phases (4 KB)
    uint8_t *scrim_ = nullptr;   // SCRIM_W x SCRIM_H, 0 = no attenuation, 255 = water hidden
    int32_t diff_[SCREEN + 2];
    lv_color_t cream_, sage_, coral_, copper_;
};

// ---------------------------------------------------------------- drip model (as step() in JS)
static float dropRate(const State &s) {
    if (s.phase == Phase::Done) return 0.f;
    if (s.grams < 0.3f) return s.phase == Phase::LastDrops ? 0.f : 1.f / 2.2f;  // heartbeat
    if (s.flow < 0.15f) return 0.f;
    return std::min(2.2f, 0.35f + 0.55f * s.flow);
}
static float dropAmp(const State &s) { return s.grams < 0.3f ? 0.55f : 0.55f + 0.25f * clampf(s.flow / 2.f); }
static float poolR(const State &s) { return RT * sqrtf(clampf(s.grams / s.target, 0.f, 1.12f)); }

void RippleField::step(const State &s) {
    const float r = dropRate(s);
    const float dt = s.clock - lastClock_;
    if (!seeded_ || dt < 0.f || dt > 1.5f) {   // first call or a jump: seed as if the rhythm had been running
        nRip_ = 0; acc_ = 0.75f; nextId_ = (uint32_t)floorf(s.clock * 3.f);
        wasDone_ = s.phase == Phase::Done;
        if (r > 0.f) {
            for (int k = maxRip_ - 1; k >= 0; --k) {
                const float born = s.clock - (k + 0.25f) / r;
                if (born < std::max(0.f, s.clock - LIFE)) continue;
                rip_[nRip_++] = {born, dropAmp(s), LIFE, 0.f, nextId_ - k - 1};
            }
        }
        lastClock_ = s.clock; seeded_ = true;
        return;
    }
    auto add = [&](const Ripple &p) {
        if (nRip_ >= maxRip_) { memmove(rip_, rip_ + 1, sizeof(Ripple) * (nRip_ - 1)); --nRip_; }
        rip_[nRip_++] = p;
    };
    acc_ += r * dt;
    while (acc_ >= 1.f) {
        acc_ -= 1.f;
        const uint32_t id = nextId_++;
        add({s.clock - (r > 0.f ? acc_ / r : 0.f), dropAmp(s) * (0.8f + 0.4f * hash01(id + 51)), LIFE, 0.f, id});
    }
    if (s.phase == Phase::Done && !wasDone_) add({s.clock, 0.9f, 3.6f, poolR(s), nextId_++});  // the shot is over
    wasDone_ = s.phase == Phase::Done;
    int w = 0;
    for (int i = 0; i < nRip_; ++i) if (s.clock - rip_[i].born < rip_[i].life) rip_[w++] = rip_[i];
    nRip_ = w;
    lastClock_ = s.clock;
}

// ---------------------------------------------------------------- element list (as build() in JS)
void RippleField::push(float cx, float cy, float ro, float ri, float alpha) {
    if (nEl_ == MAX_ELEMS || ro <= 0.f || alpha <= 0.004f) return;
    alpha = std::min(alpha, 0.995f);
    Elem &e = el_[nEl_++];
    e.cx = cx; e.cy = cy; e.ro = ro; e.ri = std::max(0.f, ri);
    e.ro2 = ro * ro; e.ri2 = e.ri * e.ri;
    e.inv2ro = 0.5f / ro; e.inv2ri = e.ri > 0.f ? 0.5f / e.ri : 0.f;
    e.L = (int32_t)lroundf(-log2f(1.f - alpha) * 256.f);
}

void RippleField::build(const State &s) {
    nEl_ = 0;
    if (!s.reduced) {
        for (int i = 0; i < nRip_; ++i) {
            const Ripple &p = rip_[i];
            const float age = s.clock - p.born;
            if (age < 0.f) continue;
            const float u = clampf(age / p.life);
            const float r0 = p.from > 0.f ? p.from : R0;
            const float r = r0 + (RMAX - r0) * (1.f - powf(1.f - u, 1.25f));
            const float a = p.amp * powf(1.f - u, 0.8f) * clampf(age / 0.3f);
            if (a < 0.012f) continue;
            const float j = JIT * clampf(r / 200.f);
            const float cx = CX + (hash01(p.id) - 0.5f) * 2.f * j, cy = CY + (hash01(p.id + 97) - 0.5f) * 2.f * j;
            push(cx, cy, r, 0.f, a * FILL);              // the disc
            push(cx, cy, r + 0.8f, r - 0.8f, a * CREST); // its crest
        }
    } else {
        static const float RR[3] = {150.f, 196.f, 242.f};
        for (int j = 0; j < 3; ++j) push(CX, CY, RR[j] + 0.7f, RR[j] - 0.7f, 0.12f - j * 0.03f);
    }
    const float rp = s.grams > 0.05f ? std::max(6.f, poolR(s)) : 0.f;
    if (rp > 0.f) {
        push(CX, CY, rp, 0.f, s.phase == Phase::Done ? 0.2f : 0.14f);  // pool
        push(CX, CY, rp, rp - 2.5f, 0.9f);                              // pool rim
    }
    push(CX, CY, RT + 1.f, RT - 1.f, 0.3f);                             // goal ring
}

// ---------------------------------------------------------------- span renderer
static inline float halfw(float r, float dy2) { const float v = r * r - dy2; return v > 0.f ? sqrtf(v) : -1.f; }

inline void RippleField::pixel(const Elem &e, int x, float dy2, int x0) {
    STAT(edgePx);
    const float dx = (float)x + 0.5f - e.cx, q2 = dx * dx + dy2;
    float c = 0.5f + (e.ro2 - q2) * e.inv2ro;          // ~ (ro - d) + 0.5, no sqrt
    if (c <= 0.f) return;
    if (c > 1.f) c = 1.f;
    if (e.ri > 0.f) {
        const float ci = 0.5f + (q2 - e.ri2) * e.inv2ri;
        if (ci <= 0.f) return;
        if (ci < 1.f) c *= ci;
    }
    const int32_t v = (int32_t)(e.L * c);
    diff_[x - x0] += v;
    diff_[x - x0 + 1] -= v;
}

// Adds one element's contribution to row diff_[]: constant spans as two writes, edge pixels by coverage.
void RippleField::rowElem(const Elem &e, float yc, int x0, int x1) {
    const float dy = yc - e.cy, dy2 = dy * dy;
    const float a = halfw(e.ro + 0.5f, dy2);           // coverage > 0 inside this
    if (a < 0.f) return;
    STAT(rowElems);
    const float b = halfw(e.ro - 0.5f, dy2);           // full outer coverage inside this
    const float c = e.ri > 0.f ? halfw(e.ri + 0.5f, dy2) : -1.f;   // hole has no effect beyond this
    const float d = e.ri > 0.5f ? halfw(e.ri - 0.5f, dy2) : -1.f;  // fully in the hole inside this
    const float cx = e.cx - 0.5f;                      // pixel index whose centre is at e.cx
    int x = std::max(x0, (int)ceilf(cx - a));
    const int xe = std::min(x1, (int)floorf(cx + a));
    if (x > xe) return;
    auto pp = [&](int to) { to = std::min(to, xe); for (; x <= to; ++x) pixel(e, x, dy2, x0); };
    auto span = [&](int to) {
        to = std::min(to, xe);
        if (to >= x) { STAT(spans); diff_[x - x0] += e.L; diff_[to + 1 - x0] -= e.L; x = to + 1; }
    };
    auto skip = [&](int to) { to = std::min(to, xe); if (to >= x) x = to + 1; };
    const bool solid = b >= 0.f && (c < 0.f || c <= b);
    if (solid && c < 0.f) {                            // row misses the hole: one solid span
        pp((int)ceilf(cx - b) - 1); span((int)floorf(cx + b)); pp(xe);
    } else if (solid) {                                // two solid spans around the hole
        pp((int)ceilf(cx - b) - 1); span((int)floorf(cx - c));
        if (d >= 0.f) { pp((int)ceilf(cx - d) - 1); skip((int)floorf(cx + d)); }
        pp((int)ceilf(cx + c) - 1); span((int)floorf(cx + b)); pp(xe);
    } else {                                           // thin ring, or the pole of a circle
        if (d >= 0.f) { pp((int)ceilf(cx - d) - 1); skip((int)floorf(cx + d)); }
        pp(xe);
    }
}

void RippleField::render(lv_draw_ctx_t *ctx) {
    lv_area_t a;
    if (!_lv_area_intersect(&a, ctx->clip_area, &water_->coords)) return;
    const lv_area_t *ba = ctx->buf_area;
    const lv_coord_t stride = lv_area_get_width(ba);
    lv_color_t *buf = (lv_color_t *)ctx->buf;
    const int x0 = a.x1, x1 = a.x2, w = x1 - x0 + 1;
    for (int y = a.y1; y <= a.y2; ++y) {
        memset(diff_, 0, sizeof(int32_t) * (w + 1));
        const float yc = (float)y + 0.5f;
        for (int k = 0; k < nEl_; ++k) rowElem(el_[k], yc, x0, x1);
        lv_color_t *dst = buf + (lv_coord_t)(y - ba->y1) * stride + (x0 - ba->x1);
        const uint8_t *sc = (scrim_ && y >= SCRIM_Y && y < SCRIM_Y + SCRIM_H) ? scrim_ + (y - SCRIM_Y) * SCRIM_W : nullptr;
        const lv_color_t *lrow[2] = {lut_[(y & 1) * 2], lut_[(y & 1) * 2 + 1]};
        int32_t acc = 0;
        STATN(written, w);
        for (int i = 0; i < w; ++i) {
            acc += diff_[i];
            int32_t v = acc;
            if (sc) {
                const unsigned sx = (unsigned)(x0 + i - SCRIM_X);
                if (sx < (unsigned)SCRIM_W) v = (v * (255 - sc[sx])) >> 8;
            }
            dst[i] = lrow[(x0 + i) & 1][v <= 0 ? 0 : (v >= 2047 ? 511 : (v >> 2))];
        }
    }
}

void RippleField::eventCb(lv_event_t *e) {
    RippleField *self = (RippleField *)lv_event_get_user_data(e);
    const lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_COVER_CHECK) {
        lv_cover_check_info_t *info = (lv_cover_check_info_t *)lv_event_get_param(e);
        if (info->res != LV_COVER_RES_MASKED) info->res = LV_COVER_RES_COVER; // we paint the ground: skip the screen bg
    } else if (code == LV_EVENT_DRAW_MAIN) {
        self->render(lv_event_get_draw_ctx(e));
    }
}

// ---------------------------------------------------------------- the clock on the goal ring
static constexpr lv_coord_t CLOCK_PAD = 6;   // box = goal ring + caps and the dot

void RippleField::placeClock(const State &s) {
    const float T = std::max(40.f, ceilf(s.winEnd * 1.2f / 10.f) * 10.f);
    const float e = std::min(s.t, T - 0.05f);
    // one redraw per visible step: 0.5 deg is about 1 px on r 112
    if (T == span_ && s.winStart == lo_ && s.winEnd == hi_ && fabsf(e - e_) * 360.f / T < 0.5f) return;
    span_ = T; lo_ = s.winStart; hi_ = s.winEnd; e_ = e;
    lv_obj_invalidate(clock_);   // 236 x 236 box; inside the water's full-screen area when ripples run
}

void RippleField::clockCb(lv_event_t *e) {
    static_cast<RippleField *>(lv_event_get_user_data(e))->drawClock(lv_event_get_draw_ctx(e));
}

void RippleField::drawClock(lv_draw_ctx_t *ctx) {
    const lv_point_t c = {(lv_coord_t)CX, (lv_coord_t)CY};
    auto deg = [&](float x) {   // JS ang(): -90 + 360 x / T, LVGL wants 0..359 clockwise from 3 o'clock
        int a = (int)lroundf(-90.f + clampf(x / span_) * 360.f) % 360;
        return (uint16_t)(a < 0 ? a + 360 : a);
    };
    auto arc = [&](lv_color_t col, lv_opa_t opa, lv_coord_t w, float x0, float x1) {
        if (x1 - x0 < 0.05f) return;
        lv_draw_arc_dsc_t d;
        lv_draw_arc_dsc_init(&d);
        d.color = col; d.opa = opa; d.width = w; d.rounded = 1;
        lv_draw_arc(ctx, &d, &c, (uint16_t)lroundf(RT + w / 2.f), deg(x0), deg(x1));
    };
    const float late = std::min(span_ - 0.05f, hi_ + (hi_ - lo_));
    arc(sage_, 140, 4, lo_, hi_);            // the window, waiting
    arc(coral_, 102, 4, hi_, late);          // the late zone, waiting
    if (e_ <= 0.f) return;
    arc(cream_, 242, 3, 0.f, std::min(e_, lo_));
    if (e_ > lo_) arc(sage_, LV_OPA_COVER, 6, lo_, std::min(e_, hi_));
    if (e_ > hi_) arc(coral_, LV_OPA_COVER, 6, hi_, e_);
    const float a = (-90.f + clampf(e_ / span_) * 360.f) * 0.01745329f;
    lv_draw_rect_dsc_t dot;
    lv_draw_rect_dsc_init(&dot);
    dot.radius = LV_RADIUS_CIRCLE;
    dot.bg_color = e_ > hi_ ? coral_ : (e_ > lo_ ? sage_ : cream_);
    const lv_coord_t dx = (lv_coord_t)lroundf(CX + RT * cosf(a)), dy = (lv_coord_t)lroundf(CY + RT * sinf(a));
    const lv_area_t box = {(lv_coord_t)(dx - 6), (lv_coord_t)(dy - 6), (lv_coord_t)(dx + 6), (lv_coord_t)(dy + 6)};
    lv_draw_rect(ctx, &dot, &box);
}

// ---------------------------------------------------------------- lifecycle
bool RippleField::create(lv_obj_t *parent) {
    cream_ = lv_color_hex(0xF6E8D8); sage_ = lv_color_hex(0xCDE3B2);
    coral_ = lv_color_hex(0xFFC3B0); copper_ = lv_color_hex(0x84432A);
    // combined alpha -> RGB565, once. RGB565 bands on soft gradients (the scrim, faint discs), so each
    // entry exists in four 2x2 ordered-dither phases: bias 0, 1/2, 3/4, 1/4 of one 565 step.
    static const float BIAS[4] = {0.f, 0.5f, 0.75f, 0.25f};
    const float c8[3] = {0xF6, 0xE8, 0xD8}, g8[3] = {0x84, 0x43, 0x2A};
    for (int ph = 0; ph < 4; ++ph)
        for (int i = 0; i < 512; ++i) {
            const float alpha = i == 0 ? 0.f : 1.f - exp2f(-(i * 4 + 2) / 256.f);
            float ch[3];
            for (int k = 0; k < 3; ++k) ch[k] = g8[k] + (c8[k] - g8[k]) * alpha;
            const int r5 = std::min(31, (int)(ch[0] / 255.f * 31.f + BIAS[ph]));
            const int g6 = std::min(63, (int)(ch[1] / 255.f * 63.f + BIAS[ph]));
            const int b5 = std::min(31, (int)(ch[2] / 255.f * 31.f + BIAS[ph]));
            lv_color_t c;
            LV_COLOR_SET_R(c, r5); LV_COLOR_SET_G(c, g6); LV_COLOR_SET_B(c, b5);
            lut_[ph][i] = c;
        }
    scrim_ = (uint8_t *)lv_mem_alloc(SCRIM_W * SCRIM_H);   // 57.8 KB, PSRAM on this board
    if (!scrim_) return false;
    for (int y = 0; y < SCRIM_H; ++y)
        for (int x = 0; x < SCRIM_W; ++x) {
            const float ex = (x + 0.5f - SCRIM_W / 2.f) / (SCRIM_W / 2.f), ey = (y + 0.5f - SCRIM_H / 2.f) / (SCRIM_H / 2.f);
            const float q = sqrtf(ex * ex + ey * ey);  // same stops as the SVG radial gradient
            const float g = q < 0.55f ? 1.f - 0.15f * q / 0.55f : (q < 1.f ? 0.85f * (1.f - (q - 0.55f) / 0.45f) : 0.f);
            scrim_[y * SCRIM_W + x] = (uint8_t)lroundf(g * 0.82f * 255.f);
        }

    water_ = lv_obj_create(parent);
    lv_obj_remove_style_all(water_);
    lv_obj_clear_flag(water_, (lv_obj_flag_t)(LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE));
    lv_obj_set_size(water_, SCREEN, SCREEN);
    lv_obj_set_pos(water_, 0, 0);
    lv_obj_add_event_cb(water_, eventCb, LV_EVENT_ALL, this);

    clock_ = lv_obj_create(parent);
    lv_obj_remove_style_all(clock_);
    lv_obj_clear_flag(clock_, (lv_obj_flag_t)(LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE));
    lv_obj_set_pos(clock_, (lv_coord_t)(CX - RT - CLOCK_PAD), (lv_coord_t)(CY - RT - CLOCK_PAD));
    lv_obj_set_size(clock_, (lv_coord_t)(2 * (RT + CLOCK_PAD) + 1), (lv_coord_t)(2 * (RT + CLOCK_PAD) + 1));
    lv_obj_add_event_cb(clock_, clockCb, LV_EVENT_DRAW_MAIN, this);
    e_ = -1.f;
    seeded_ = false;
    return true;
}

void RippleField::update(const State &s) {
    step(s);
    build(s);
    placeClock(s);
    // Invalidate only when the water changed. Ripples alive (or the last one just left): their discs
    // span the screen, so the whole object. Otherwise only the pool and goal ring box.
    uint32_t sig = 2166136261u;
    for (int i = 0; i < nEl_; ++i) {
        const int32_t k[4] = {(int32_t)(el_[i].cx * 4), (int32_t)(el_[i].cy * 4), (int32_t)(el_[i].ro * 4), el_[i].L};
        for (int32_t v : k) { sig ^= (uint32_t)v; sig *= 16777619u; }
    }
    if (sig == sig_) return;
    sig_ = sig;
    const bool full = nRip_ > 0 || hadRipples_;
    hadRipples_ = nRip_ > 0;
    if (full) {
        lv_obj_invalidate(water_);
    } else {
        lv_area_t box = {(lv_coord_t)(CX - RT - 4), (lv_coord_t)(CY - RT - 4), (lv_coord_t)(CX + RT + 4), (lv_coord_t)(CY + RT + 4)};
        lv_obj_invalidate_area(water_, &box);
    }
}

void RippleField::destroy() {
    if (water_) lv_obj_del(water_);
    if (clock_) lv_obj_del(clock_);
    water_ = clock_ = nullptr;
    if (scrim_) lv_mem_free(scrim_);
    scrim_ = nullptr;
}

}  // namespace ripples

// ---------------------------------------------------------------- bench adapter
namespace anita::bench {
namespace {
ripples::RippleField g_field;
void create(lv_obj_t *scr, const Knobs &k) {
    g_field.maxRip_ = k.lite ? 4 : ripples::MAX_RIPPLES;
    g_field.create(scr);
}
void update(const Shot &s, float) {
    ripples::State st;
    st.t = s.tShot;
    st.clock = s.t;
    st.grams = s.grams;
    st.target = s.target;
    st.winStart = s.windowStart;
    st.winEnd = s.windowEnd;
    st.flow = s.flow;
    static const ripples::Phase PH[5] = {ripples::Phase::Preinfusion, ripples::Phase::Ramp, ripples::Phase::Extraction,
                                         ripples::Phase::LastDrops, ripples::Phase::Done};
    st.phase = PH[s.phase];
    st.reduced = false;
    g_field.update(st);
}
void destroy() { g_field.destroy(); }
} // namespace
const Variant RIPPLES = {"ripples", create, update, destroy};
} // namespace anita::bench
#endif
