// Bench copy of docs/design/v2 anim-orbit-lvgl/CremaField.cpp, only built by env:display-anim-bench. Changes:
// the cover check writes info->res directly (lv_event_set_cover_res cannot lift the base class's NOT_COVER),
// the `active` circle count knob, and the bench adapter at the end.
#ifdef ANITA_ANIM_BENCH
#ifdef ANIM_BENCH_FAST
#pragma GCC optimize("O3", "fast-math") // bench knob: does the compiler alone close the gap?
#endif
#include "OrbitField.h"
#include "BenchTypes.h"
#include <esp_heap_caps.h>

#include <math.h>
#include <string.h>

#if LV_COLOR_DEPTH != 16 || LV_COLOR_16_SWAP != 0
#error "CremaField writes native RGB565 straight into the draw buffer"
#endif

namespace anita::bench {

namespace {

constexpr float FCX = 240.0f, FCY = 220.0f; // bloom centre
constexpr float E0 = 46.0f, E1 = 262.0f;    // envelope radius at 0 g and at the target
constexpr float OMEGA = 0.17f;              // rad per spin unit
constexpr float PI_F = 3.14159265f;
constexpr float RIM = 1.6f; // rim light, relative to the fill

struct Family {
    int n;
    float d, r, a0, w, a, br; // orbit k, radius k (x E), start angle, speed, alpha weight, breath rate
};
constexpr Family FAM[3] = {
    {3, 0.13f, 0.34f, 0.00f, 1.00f, 1.00f, 0.29f},  // inner, clockwise
    {5, 0.36f, 0.36f, 0.63f, -0.62f, 0.90f, 0.21f}, // middle, counter-clockwise
    {7, 0.64f, 0.38f, 0.20f, 0.40f, 0.78f, 0.16f},  // outer, clockwise and slowest
};

struct Scrim {
    float cx, cy, rx, ry, k, pl, sg;
};
constexpr Scrim SCRIM[2] = {
    {240.0f, 362.0f, 300.0f, 120.0f, 0.88f, 0.20f, 0.40f}, // the "27 s | 31.0 g" pair
    {240.0f, 50.0f, 300.0f, 100.0f, 0.85f, 0.20f, 0.40f},  // phase name or verdict
};

constexpr float CREAM[3] = {246, 232, 216};
constexpr float HONEY[3] = {248, 211, 138};
constexpr float AMBER[3] = {242, 184, 116};

// 4 x 4 ordered dither, 0..30 in steps of 2, added below the cut of the 565 blend
constexpr uint8_t BAYER[4][4] = {{0, 16, 4, 20}, {24, 8, 28, 12}, {6, 22, 2, 18}, {30, 14, 26, 10}};

// one row of light: interior spans as a difference array, anti-aliased edges per pixel
int32_t g_span[CremaField::W + 2];
int32_t g_edge[CremaField::W + 2];

inline float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
inline float smooth(float x) {
    x = clampf(x, 0.0f, 1.0f);
    return x * x * (3.0f - 2.0f * x);
}
inline int clampi(int v, int a, int b) { return v < a ? a : (v > b ? b : v); }

inline uint16_t rgb565(float r, float g, float b) {
    const int R = clampi(static_cast<int>(r + 0.5f), 0, 255), G = clampi(static_cast<int>(g + 0.5f), 0, 255),
              B = clampi(static_cast<int>(b + 0.5f), 0, 255);
    return static_cast<uint16_t>(((R >> 3) << 11) | ((G >> 2) << 5) | (B >> 3));
}

// fg over bg with a5 in 0..32: the 0x07E0F81F trick, one multiply for all three channels.
// d5 (0..31) is an ordered dither added to every channel below the cut, so soft gradients
// do not band in RGB565 (each channel lands on floor or floor + 1 of the exact value).
inline uint16_t blend565(uint16_t fg, uint16_t bg, uint32_t a5, uint32_t d5) {
    const uint32_t f = (fg | (static_cast<uint32_t>(fg) << 16)) & 0x07E0F81Fu;
    const uint32_t b = (bg | (static_cast<uint32_t>(bg) << 16)) & 0x07E0F81Fu;
    const uint32_t r = (((((f - b) * a5) + d5 * 0x00200801u) >> 5) + b) & 0x07E0F81Fu;
    return static_cast<uint16_t>(r | (r >> 16));
}

float scrimProfile(float d, const Scrim &s) {
    d = fabsf(d);
    if (d <= s.pl)
        return 1.0f;
    const float u = (d - s.pl) / s.sg;
    return expf(-u * u);
}

} // namespace

void CremaField::create(lv_obj_t *parent, const uint16_t *ground) {
    ground_ = ground;
    obj_ = lv_obj_create(parent);
    lv_obj_remove_style_all(obj_);
    lv_obj_set_pos(obj_, 0, 0);
    lv_obj_set_size(obj_, W, H);
    lv_obj_clear_flag(obj_, static_cast<lv_obj_flag_t>(LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE));
    lv_obj_add_flag(obj_, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_background(obj_); // under every screen container, above the root's ground
    lv_obj_add_event_cb(obj_, eventCb, LV_EVENT_COVER_CHECK, this);
    lv_obj_add_event_cb(obj_, eventCb, LV_EVENT_DRAW_MAIN, this);
    for (int s = 0; s < 2; s++) {
        for (int x = 0; x < W; x++)
            scrimX_[s][x] = static_cast<uint8_t>(255.0f * scrimProfile((x + 0.5f - SCRIM[s].cx) / SCRIM[s].rx, SCRIM[s]) + 0.5f);
        for (int y = 0; y < H; y++)
            scrimY_[s][y] =
                static_cast<uint8_t>(255.0f * SCRIM[s].k * scrimProfile((y + 0.5f - SCRIM[s].cy) / SCRIM[s].ry, SCRIM[s]) + 0.5f);
    }
    start();
}

void CremaField::start() {
    spin_ = 0.0f;
    lutAlpha_ = -1.0f;
    hasBox_ = false;
}

void CremaField::setVisible(bool on) {
    if (on)
        lv_obj_clear_flag(obj_, LV_OBJ_FLAG_HIDDEN);
    else
        lv_obj_add_flag(obj_, LV_OBJ_FLAG_HIDDEN);
}

void CremaField::rebuildLut(float a) {
    // source-over of k equal circles of alpha a gives 1 - (1 - a)^k; for a light sum S that is 1 - (1 - a)^(S / a)
    lutAlpha_ = a;
    const float q = powf(1.0f - a, (1.0f / 256.0f) / a);
    float tr = 1.0f;
    for (int i = 0; i < 1024; i++) {
        lut_[i] = static_cast<uint8_t>(255.0f * (1.0f - tr) + 0.5f);
        tr *= q;
    }
}

void CremaField::computeBox(lv_area_t *box) const {
    float x1 = W, y1 = H, x2 = -1, y2 = -1;
    for (int i = 0; i < active; i++) {
        const Circle &c = c_[i];
        const float r = c.r + 2.0f;
        x1 = fminf(x1, c.x - r);
        y1 = fminf(y1, c.y - r);
        x2 = fmaxf(x2, c.x + r);
        y2 = fmaxf(y2, c.y + r);
    }
    box->x1 = static_cast<lv_coord_t>(clampi(static_cast<int>(floorf(x1)), 0, W - 1));
    box->y1 = static_cast<lv_coord_t>(clampi(static_cast<int>(floorf(y1)), 0, H - 1));
    box->x2 = static_cast<lv_coord_t>(clampi(static_cast<int>(ceilf(x2)), 0, W - 1));
    box->y2 = static_cast<lv_coord_t>(clampi(static_cast<int>(ceilf(y2)), 0, H - 1));
}

void CremaField::tick(const CremaInput &in, float dt) {
    const float p = clampf(in.target > 0.0f ? in.grams / in.target : 0.0f, 0.0f, 1.0f);
    const float E = E0 + (E1 - E0) * powf(p, 0.9f);
    const float t = in.t, ws = in.windowStart, we = in.windowEnd;
    const float warm =
        t < ws ? 0.0f : 0.45f * smooth((t - ws) / 1.0f) + 0.55f * clampf((t - ws) / fmaxf(0.1f, we - ws), 0.0f, 1.0f);
    const float late = t > we ? smooth((t - we) / 3.0f) : 0.0f;
    float col[3];
    for (int i = 0; i < 3; i++) {
        const float c = CREAM[i] + (HONEY[i] - CREAM[i]) * warm;
        col[i] = c + (AMBER[i] - c) * late;
    }
    const float alpha = (0.07f + 0.09f * p) * (1.0f + 0.15f * clampf(warm * 2.0f, 0.0f, 1.0f));
    const float f = clampf(in.flow / 2.2f, 0.0f, 1.0f);
    // after Stop the orbit slows with the drips and comes to rest below 0.05 g/s (then no more redraws)
    const float rate = in.pumpRunning ? 0.35f + 0.65f * f : (in.flow < 0.05f ? 0.0f : 0.65f * f);
    if (!in.reduced)
        spin_ += dt * rate;
    const float s = in.reduced ? 0.6f : spin_;

    Circle prev[N];
    memcpy(prev, c_, sizeof(c_));
    int k = 0;
    for (int fi = 0; fi < 3; fi++) {
        const Family &fa = FAM[fi];
        const float breath = in.reduced ? 1.0f : 1.0f + 0.05f * sinf(fa.br * s + fi * 2.1f);
        for (int j = 0; j < fa.n; j++, k++) {
            const float ang = fa.a0 + j * 2.0f * PI_F / fa.n + fa.w * OMEGA * s;
            const float d = fa.d * E * breath;
            Circle &c = c_[k];
            c.x = FCX + d * cosf(ang);
            c.y = FCY + d * sinf(ang);
            c.r = fa.r * E;
            c.inv2r = 0.5f / c.r;
            c.a12 = static_cast<int32_t>(alpha * fa.a * 4096.0f + 0.5f);
        }
    }
    const uint16_t tint = rgb565(col[0], col[1], col[2]);
    if (fabsf(alpha - lutAlpha_) > 0.0005f)
        rebuildLut(alpha);

    const bool changed = !hasBox_ || tint != tint_ || memcmp(prev, c_, sizeof(c_)) != 0;
    tint_ = tint;
    if (!changed)
        return; // at rest (Done, or nothing flowing in reduced mode): no redraw, no CPU
    lv_area_t box;
    computeBox(&box);
    lv_area_t inv = box;
    if (hasBox_) {
        inv.x1 = LV_MIN(inv.x1, box_.x1);
        inv.y1 = LV_MIN(inv.y1, box_.y1);
        inv.x2 = LV_MAX(inv.x2, box_.x2);
        inv.y2 = LV_MAX(inv.y2, box_.y2);
    }
    box_ = box;
    hasBox_ = true;
    if (obj_ && !lv_obj_has_flag(obj_, LV_OBJ_FLAG_HIDDEN)) {
        lv_area_t a = inv; // field coordinates are screen coordinates (the field sits at 0, 0)
        lv_obj_invalidate_area(obj_, &a);
    }
}

void CremaField::renderInto(uint16_t *buf, const lv_area_t &ba, const lv_area_t &clip) const {
    const int32_t stride = lv_area_get_width(&ba);
    const int x0 = clip.x1, w = clip.x2 - clip.x1 + 1;
    for (int y = clip.y1; y <= clip.y2; y++) {
        uint16_t *dst = buf + static_cast<int32_t>(y - ba.y1) * stride + (x0 - ba.x1);
        const uint16_t *gnd = ground_ + static_cast<int32_t>(y) * W + x0;
        if (!hasBox_ || y < box_.y1 || y > box_.y2) {
            memcpy(dst, gnd, w * sizeof(uint16_t));
            continue;
        }
        memset(g_span, 0, (w + 1) * sizeof(int32_t));
        memset(g_edge, 0, w * sizeof(int32_t));
        const float py = y + 0.5f;
        bool lit = false;
        for (int i = 0; i < active; i++) {
            const Circle &c = c_[i];
            const float dy = py - c.y, ro = c.r + 1.0f;
            if (dy <= -ro || dy >= ro)
                continue;
            const float dy2 = dy * dy, hwo = sqrtf(ro * ro - dy2), ri = c.r - 2.4f;
            // pixel px is inside when |px + 0.5 - cx| <= half width
            const int bl = static_cast<int>(floorf(c.x - hwo - 0.5f)) - x0;
            const int br = static_cast<int>(ceilf(c.x + hwo - 0.5f)) - x0;
            int il = 1, ir = 0; // empty interior
            if (ri > 0.0f && dy2 < ri * ri) {
                const float hwi = sqrtf(ri * ri - dy2);
                il = static_cast<int>(ceilf(c.x - hwi - 0.5f)) - x0;
                ir = static_cast<int>(floorf(c.x + hwi - 0.5f)) - x0;
            }
            if (br < 0 || bl >= w)
                continue;
            lit = true;
            if (il <= ir) { // plain fill: two writes into the difference array
                const int a = clampi(il, 0, w), b = clampi(ir + 1, 0, w);
                if (a < b) {
                    g_span[a] += c.a12;
                    g_span[b] -= c.a12;
                }
            }
            // anti-aliased edge and rim, pixel by pixel, on [bl, il - 1] and [ir + 1, br]
            const int segs[2][2] = {{bl, (il <= ir ? il - 1 : br)}, {(il <= ir ? ir + 1 : 1), (il <= ir ? br : 0)}};
            for (int sgi = 0; sgi < 2; sgi++) {
                const int e0 = clampi(segs[sgi][0], 0, w - 1), e1 = clampi(segs[sgi][1], 0, w - 1);
                if (segs[sgi][1] < 0 || segs[sgi][0] >= w || segs[sgi][0] > segs[sgi][1])
                    continue;
                for (int lx = e0; lx <= e1; lx++) {
                    const float dx = lx + x0 + 0.5f - c.x;
                    const float d = (dx * dx + dy2 - c.r * c.r) * c.inv2r; // signed distance to the edge, px
                    const float fill = clampf(0.5f - d, 0.0f, 1.0f);
                    const float rim = fmaxf(0.0f, 1.0f - fabsf(d + 0.7f) * (1.0f / 1.2f));
                    g_edge[lx] += static_cast<int32_t>(c.a12 * (fill + RIM * rim));
                }
            }
        }
        if (!lit) {
            memcpy(dst, gnd, w * sizeof(uint16_t));
            continue;
        }
        const uint32_t ky0 = scrimY_[0][y], ky1 = scrimY_[1][y];
        const uint8_t *by = BAYER[y & 3];
        int32_t run = 0;
        for (int i = 0; i < w; i++) {
            run += g_span[i];
            int32_t s = run + g_edge[i];
            const uint16_t bg = gnd[i];
            if (s <= 0) {
                dst[i] = bg;
                continue;
            }
            const int fx = x0 + i;
            int32_t li = s >> 4; // 1/4096 -> 1/256 steps
            if (li > 1023)
                li = 1023;
            uint32_t a = lut_[li]; // 0..255, the composited light, as source-over gives it
            if (ky0)
                a = (a * (256u - ((ky0 * scrimX_[0][fx]) >> 8))) >> 8; // the scrim thins the light, as in the browser
            if (ky1)
                a = (a * (256u - ((ky1 * scrimX_[1][fx]) >> 8))) >> 8;
            // alpha to 5 bits with its own dither (the transposed matrix, 0..7): one alpha step moves green by
            // about 1 LSB, which the output dither alone cannot hide
            uint32_t a5 = (a + (BAYER[fx & 3][y & 3] >> 2)) >> 3;
            if (a5 > 32)
                a5 = 32;
            dst[i] = a5 ? blend565(tint_, bg, a5, by[fx & 3]) : bg;
        }
    }
}

void CremaField::eventCb(lv_event_t *e) {
    auto *self = static_cast<CremaField *>(lv_event_get_user_data(e));
    const lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_COVER_CHECK) {
        // we paint every pixel, so LVGL can skip the root's ground image underneath
        lv_cover_check_info_t *info = static_cast<lv_cover_check_info_t *>(lv_event_get_param(e));
        if (info->res != LV_COVER_RES_MASKED && _lv_area_is_in(info->area, &self->obj_->coords, 0))
            info->res = LV_COVER_RES_COVER;
        return;
    }
    if (code != LV_EVENT_DRAW_MAIN)
        return;
    lv_draw_ctx_t *ctx = lv_event_get_draw_ctx(e);
    lv_area_t clip;
    if (!_lv_area_intersect(&clip, ctx->clip_area, &self->obj_->coords))
        return;
    self->renderInto(static_cast<uint16_t *>(ctx->buf), *ctx->buf_area, clip);
}

// ---------------------------------------------------------------- bench adapter
namespace {
CremaField g_field;
uint16_t *g_ground = nullptr;

// The v2 copper radial ground (as img_ground would be), with a +-1/2 LSB dither, in PSRAM.
void buildGround() {
    g_ground = static_cast<uint16_t *>(heap_caps_malloc(480 * 480 * 2, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    for (int y = 0; y < 480; y++)
        for (int x = 0; x < 480; x++) {
            float d = sqrtf((x + .5f - 240) * (x + .5f - 240) + (y + .5f - 221) * (y + .5f - 221)) / 278.f;
            if (d > 1)
                d = 1;
            const float c0[3] = {0x8C, 0x4A, 0x2C}, c1[3] = {0x84, 0x43, 0x2A}, c2[3] = {0x6A, 0x30, 0x18};
            float o[3];
            for (int k = 0; k < 3; k++)
                o[k] = d < .6f ? c0[k] + (c1[k] - c0[k]) * d / .6f : c1[k] + (c2[k] - c1[k]) * (d - .6f) / .4f;
            const float n = static_cast<float>((x * 1103515245u + y * 12345u + (x ^ y) * 2654435761u) % 1000u) / 1000.f - 0.5f;
            g_ground[y * 480 + x] = rgb565(o[0] + n * 8, o[1] + n * 4, o[2] + n * 8);
        }
}

void create(lv_obj_t *scr, const Knobs &k) {
    if (!g_ground)
        buildGround();
    g_field.active = k.lite ? 8 : CremaField::N;
    g_field.create(scr, g_ground);
    g_field.setVisible(true);
    g_field.start();
}
void update(const Shot &s, float dt) {
    CremaInput in{s.tShot, s.grams, s.target, s.windowStart, s.windowEnd, s.flow, !s.stopped, false};
    g_field.tick(in, dt);
}
void destroy() {}
} // namespace
const Variant ORBIT = {"orbit", create, update, destroy};

} // namespace anita::bench
#endif
