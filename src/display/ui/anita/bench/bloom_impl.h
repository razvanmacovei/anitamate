// AnitaMate v2 brewing animation "Bloom" for LVGL 8.4 (RGB565, software rendering, no GPU).
// Bench copy of docs/design/v2 anim-bloom-lvgl.cpp (demo screen removed, g_lite knob added). Included by
// BloomAnim.cpp and BloomNaiveAnim.cpp (the latter with BLOOM_NAIVE 1 and the namespace renamed).
//
// One full-screen lv_obj paints the bloom itself in LV_EVENT_DRAW_MAIN with a scanline span renderer:
// every element is a flat-alpha cream circle (fill) or a thin cream ring (edge), so for each pixel the
// colour depends only on how many circles of each kind cover it. Per row we intersect the row with the
// 21 circles (sqrt per circle per row), sort the crossings, and fill the runs between crossings from a
// precomputed colour table: colour = LUT[coverage level][ground index]. The ground index map bakes the
// copper radial gradient (with ordered dither) and the text scrim, so the per-pixel work is one byte
// read, one table read and one 16-bit write. Crossing pixels get exact horizontal coverage (AA).
//
// The time window arc at 12 o'clock is drawn with lv_draw_arc in the same event, on top of the bloom.
// Side arcs, phase line, the pair and Stop are the app's existing widgets, created as siblings on top
// (bloom_demo_create() below adds stand-ins so the benchmark has a realistic overlay).
//
// Build: C++17, LVGL 8.4 with LV_COLOR_DEPTH 16. No lv_arc / lv_btn widgets needed (the anita UI has
// LV_USE_ARC 0). Define BLOOM_NAIVE 1 to build the comparison variant: 21 plain lv_obj circles.

#include <lvgl.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#if defined(ESP_PLATFORM)
#include <esp_heap_caps.h>
#endif

#ifndef BLOOM_PROFILE_BEGIN // optional hooks: time the span renderer alone (e.g. esp_timer_get_time())
#define BLOOM_PROFILE_BEGIN()
#define BLOOM_PROFILE_END(pixels)
#endif
#ifndef BLOOM_NAIVE
#define BLOOM_NAIVE 0
#endif
// Fonts: the anita build declares am_* through LV_FONT_CUSTOM_DECLARE in lv_conf.h (Montserrat is off).
#ifndef BLOOM_FONT_PAIR
#define BLOOM_FONT_PAIR (&am_fraunces_34) // the v2 pair wants a Fraunces 64 px digits-only font (not in the tree yet)
#endif
#ifndef BLOOM_FONT_TEXT
#define BLOOM_FONT_TEXT (&am_nunito_22)
#endif

namespace bloom {

// ---------------------------------------------------------------- parameters (mirror anim-bloom.js)
constexpr int W = 480, H = 480, N = 7;
constexpr float R_BUD = 64, R_OPEN = 240, GROW = 0.7f, K_BUD = 0.24f, K_OPEN = 0.74f;
constexpr float FILL_A = 0.09f, EDGE_A = 0.16f, EDGE_W = 1.5f, GHOST_A = 0.10f, GHOST_W = 1.25f;
constexpr float TURN_DEG = 1.2f, BREATH_T = 4.0f, BREATH_A = 0.08f;
constexpr float SPIRAL_D = 0.50f, SPIRAL_R = 0.12f, SPIRAL_A = 0.40f;
constexpr float R_HEART = 84, HEART_P = 0.5f, HEART_A = 0.06f, HEART_EDGE_A = EDGE_A * 1.4f;
constexpr float ARC_R = 228, ARC_HALF = 24;
struct Scrim { float cx, cy, rx, ry, a; };
constexpr Scrim SCRIMS[2] = {{240, 362, 170, 58, 0.78f}, {240, 55, 140, 30, 0.70f}};
constexpr float PI_F = 3.14159265358979f;

static const lv_color_t CREAM = LV_COLOR_MAKE(0xF6, 0xE8, 0xD8);
static const lv_color_t SAGE = LV_COLOR_MAKE(0xCD, 0xE3, 0xB2);
static const lv_color_t CORAL = LV_COLOR_MAKE(0xFF, 0xC3, 0xB0);

struct State {
    float t = 0, grams = 0, target = 36, windowStart = 25, windowEnd = 32, flow = 0;
    float tStop = -1;     // < 0 while brewing
    bool reduced = false; // prefers reduced motion: no turn, no breathing
};

static int g_lite = 0; // bench knob: 1 = no heart rosette (14 circles instead of 21)

struct Circle { float x, y, r; };
struct Geometry {
    float p = 0;
    Circle petals[N], heart[N];
    float heartA = 0, ghostA = GHOST_A;
};

static inline float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
static inline float smoothf(float a, float b, float v) { float x = clampf((v - a) / (b - a), 0, 1); return x * x * (3 - 2 * x); }

static void layout(float p, float reach, float rot, Circle *out) {
    const float k = K_BUD + (K_OPEN - K_BUD) * p;
    const float r = reach / (1 + k), d = k * r;
    const float u = powf(1 - p, 1.5f);
    for (int i = 0; i < N; i++) {
        const float f = (float)i / (N - 1);
        const float di = d * (1 - u * f * SPIRAL_D), ri = r * (1 - u * f * SPIRAL_R);
        const float a = rot + i * 2 * PI_F / N - PI_F / 2 + u * f * SPIRAL_A;
        out[i] = {240 + di * cosf(a), 240 + di * sinf(a), ri};
    }
}

static void geometry(const State &s, Geometry &g) {
    const float p = clampf(s.grams / (s.target > 0 ? s.target : 1), 0, 1);
    float rot = 0, breath = 0;
    if (!s.reduced) {
        const float w = TURN_DEG * PI_F / 180;
        rot = (s.tStop >= 0 && s.t > s.tStop) ? w * (s.tStop + 0.8f * (1 - expf(-(s.t - s.tStop) / 0.8f))) : w * s.t;
        const float amp = BREATH_A * (1 - smoothf(0, 0.05f, p));
        breath = amp * (0.5f - 0.5f * cosf(2 * PI_F * s.t / BREATH_T));
    }
    const float reach = (R_BUD + (R_OPEN - R_BUD) * powf(p, GROW)) * (1 + breath);
    g.p = p;
    layout(p, reach, rot, g.petals);
    layout(HEART_P, R_HEART * (1 + breath), -0.6f * rot + PI_F / N, g.heart);
    g.heartA = g_lite ? 0 : p;
    g.ghostA = GHOST_A * ceilf((1 - p) * 8) / 8;
}

static void window_arc(const State &s, float &fill, int &zone) {
    const float te = s.tStop >= 0 ? fminf(s.t, s.tStop) : s.t;
    fill = clampf(te / (s.windowStart > 0 ? s.windowStart : 1), 0, 1);
    zone = te < s.windowStart ? 0 : (te <= s.windowEnd ? 1 : 2);
}

#if !BLOOM_NAIVE
static void *big_alloc(size_t n) {
#if defined(ESP_PLATFORM)
    return heap_caps_malloc(n, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
#else
    return malloc(n);
#endif
}
static void *fast_alloc(size_t n) {
#if defined(ESP_PLATFORM)
    void *p = heap_caps_malloc(n, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    return p ? p : big_alloc(n);
#else
    return malloc(n);
#endif
}
#endif

static lv_obj_t *s_obj = nullptr;
static State s_state;
static Geometry s_geo;
static lv_area_t s_prev = {0, 0, -1, -1};
static float s_prevGhostA = -1, s_prevHeartA = -1;
static float s_arcFill = 0;
static int s_arcZone = 0;

// ---------------------------------------------------------------- comparison variant: 21 lv_obj circles
#if BLOOM_NAIVE
static lv_obj_t *s_petal[N], *s_heart[N], *s_ghost[N], *s_arcObj;

static lv_obj_t *circle_obj(lv_obj_t *parent) {
    lv_obj_t *o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_clear_flag(o, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_radius(o, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(o, CREAM, 0);
    lv_obj_set_style_border_color(o, CREAM, 0);
    return o;
}
static void place(lv_obj_t *o, const Circle &c) {
    const lv_coord_t r = (lv_coord_t)lroundf(c.r);
    lv_obj_set_pos(o, (lv_coord_t)lroundf(c.x) - r, (lv_coord_t)lroundf(c.y) - r);
    lv_obj_set_size(o, 2 * r, 2 * r);
}
static void arc_draw_cb(lv_event_t *e);

lv_obj_t *create(lv_obj_t *parent) {
    s_obj = lv_obj_create(parent);
    lv_obj_remove_style_all(s_obj);
    lv_obj_set_size(s_obj, W, H);
    lv_obj_clear_flag(s_obj, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(s_obj, lv_color_hex(0x84432A), 0); // flat ground: no gradient in this variant
    lv_obj_set_style_bg_opa(s_obj, LV_OPA_COVER, 0);
    Circle ghost[N];
    layout(1, R_OPEN, 0, ghost);
    for (int i = 0; i < N; i++) {
        s_ghost[i] = circle_obj(s_obj);
        lv_obj_set_style_bg_opa(s_ghost[i], LV_OPA_TRANSP, 0);
        lv_obj_set_style_border_width(s_ghost[i], 1, 0);
        place(s_ghost[i], ghost[i]);
    }
    for (int i = 0; i < N; i++) {
        s_petal[i] = circle_obj(s_obj);
        lv_obj_set_style_bg_opa(s_petal[i], (lv_opa_t)(FILL_A * 255), 0);
        lv_obj_set_style_border_width(s_petal[i], 2, 0);
        lv_obj_set_style_border_opa(s_petal[i], (lv_opa_t)(EDGE_A * 255), 0);
    }
    for (int i = 0; i < N; i++) {
        s_heart[i] = circle_obj(s_obj);
        lv_obj_set_style_border_width(s_heart[i], 2, 0);
    }
    s_arcObj = lv_obj_create(s_obj);
    lv_obj_remove_style_all(s_arcObj);
    lv_obj_set_size(s_arcObj, W, 40);
    lv_obj_clear_flag(s_arcObj, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(s_arcObj, arc_draw_cb, LV_EVENT_DRAW_MAIN, nullptr);
    return s_obj;
}

void update(const State &s) {
    s_state = s;
    geometry(s, s_geo);
    window_arc(s, s_arcFill, s_arcZone);
    for (int i = 0; i < N; i++) {
        place(s_petal[i], s_geo.petals[i]);
        place(s_heart[i], s_geo.heart[i]);
        lv_obj_set_style_bg_opa(s_heart[i], (lv_opa_t)(HEART_A * s_geo.heartA * 255), 0);
        lv_obj_set_style_border_opa(s_heart[i], (lv_opa_t)(HEART_EDGE_A * s_geo.heartA * 255), 0);
        lv_obj_set_style_border_opa(s_ghost[i], (lv_opa_t)(s_geo.ghostA * 255), 0);
    }
    lv_obj_invalidate(s_arcObj);
}
#else
// ---------------------------------------------------------------- span renderer
enum { C_PETAL, C_HEART, C_PETAL_EDGE, C_HEART_EDGE, C_GHOST_EDGE, C_COUNT };
constexpr int LEVELS = 32;     // coverage levels (max coverage is ~0.6, so steps of ~2 % alpha)
constexpr int MAX_EV = N * 16; // per petal index: 2 fills x 2 crossings + 3 rings x 4 crossings
struct Ev { float x; uint8_t cls; int8_t d; };

static uint8_t *s_map = nullptr;   // W*H: ground level (4 bits) | scrim level (3 bits) | checker phase (1 bit), PSRAM (230 KB)
static lv_color_t *s_lut = nullptr; // LEVELS * 256 colours, internal RAM (16 KB)
static Circle s_ghost[N];
static float s_F[C_COUNT][8];       // (1 - alpha)^count, per frame
static float s_alpha[C_COUNT];

static void ground_rgb(float f, float *rgb) { // the v2 copper radial gradient, f = distance / 278.4
    const float s0[3] = {0x8C, 0x4A, 0x2C}, s1[3] = {0x84, 0x43, 0x2A}, s2[3] = {0x6A, 0x30, 0x18};
    const float *a = f < 0.6f ? s0 : s1, *b = f < 0.6f ? s1 : s2;
    const float t = f < 0.6f ? f / 0.6f : (f - 0.6f) / 0.4f;
    for (int i = 0; i < 3; i++) rgb[i] = a[i] + (b[i] - a[i]) * t;
}

// RGB565 with rounding (lv_color_make truncates, which tints dark copper green) and a +-1/4 step bias
// per checker phase, so neighbouring pixels average to the exact 8-bit colour.
static lv_color_t rgb565(const float *rgb, float bias) {
    const int r = (int)clampf(floorf(rgb[0] * 31 / 255 + 0.5f + bias), 0, 31);
    const int g = (int)clampf(floorf(rgb[1] * 63 / 255 + 0.5f + bias), 0, 63);
    const int b = (int)clampf(floorf(rgb[2] * 31 / 255 + 0.5f + bias), 0, 31);
    return lv_color_make((uint8_t)(r << 3 | 4), (uint8_t)(g << 2 | 2), (uint8_t)(b << 3 | 4));
}

static float scrim_at(float x, float y) {
    float keep = 1;
    for (const Scrim &s : SCRIMS) {
        const float ex = (x - s.cx) / s.rx, ey = (y - s.cy) / s.ry, e = sqrtf(ex * ex + ey * ey);
        float v = 0;
        if (e < 0.55f) v = s.a * (1 - 0.28f * e / 0.55f);
        else if (e < 1) v = s.a * 0.72f * (1 - (e - 0.55f) / 0.45f);
        keep *= 1 - v;
    }
    return 1 - keep;
}

static void build_tables() {
    static const uint8_t bayer[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
    s_map = (uint8_t *)big_alloc(W * H);
    s_lut = (lv_color_t *)fast_alloc(LEVELS * 256 * sizeof(lv_color_t));
    for (int y = 0; y < H; y++) {
        for (int x = 0; x < W; x++) {
            const float dither = (bayer[y & 3][x & 3] + 0.5f) / 16.0f;
            const float dx = x + 0.5f - 240, dy = y + 0.5f - 220.8f;
            const float f = clampf(sqrtf(dx * dx + dy * dy) / 278.4f, 0, 1);
            const int g = (int)clampf(floorf(f * 15 + dither), 0, 15);
            const int sl = (int)clampf(floorf(scrim_at(x + 0.5f, y + 0.5f) * 7 + dither), 0, 7);
            s_map[y * W + x] = (uint8_t)(g << 4 | sl << 1 | ((x ^ y) & 1));
        }
    }
    for (int lv = 0; lv < LEVELS; lv++) {
        for (int m = 0; m < 256; m++) {
            float rgb[3];
            ground_rgb((m >> 4) / 15.0f, rgb);
            const float a = (float)lv / (LEVELS - 1) * (1 - ((m >> 1) & 7) / 7.0f);
            const float cream[3] = {0xF6, 0xE8, 0xD8};
            for (int i = 0; i < 3; i++) rgb[i] += (cream[i] - rgb[i]) * a;
            s_lut[lv * 256 + m] = rgb565(rgb, (m & 1) ? 0.25f : -0.25f);
        }
    }
    layout(1, R_OPEN, 0, s_ghost);
}

static void frame_tables() {
    s_alpha[C_PETAL] = FILL_A;
    s_alpha[C_HEART] = HEART_A * s_geo.heartA;
    s_alpha[C_PETAL_EDGE] = EDGE_A;
    s_alpha[C_HEART_EDGE] = HEART_EDGE_A * s_geo.heartA;
    s_alpha[C_GHOST_EDGE] = s_geo.ghostA;
    for (int c = 0; c < C_COUNT; c++) {
        float v = 1;
        for (int k = 0; k < 8; k++) { s_F[c][k] = v; v *= 1 - s_alpha[c]; }
    }
}

static inline float coverage(const int8_t *cnt) {
    float keep = 1;
    for (int c = 0; c < C_COUNT; c++) keep *= s_F[c][cnt[c] > 7 ? 7 : cnt[c]];
    return 1 - keep;
}

// Crossing slots never change: slot k always belongs to the same circle and crossing kind, and the array
// keeps last row's order, so the insertion sort sees nearly sorted input (O(n) per row, not O(n^2)).
// Crossings that do not exist on this row (circle missed, class switched off) park at +inf.
enum { K_FILL_L, K_FILL_R, K_RING_LO, K_RING_LI, K_RING_RI, K_RING_RO };
static Ev s_ev[MAX_EV];
static uint8_t s_evCirc[MAX_EV], s_evKind[MAX_EV];
static Ev *s_evOrder[MAX_EV];
static bool s_evInit = false;

static void init_slots() {
    int n = 0;
    auto add = [&](int circ, uint8_t cls, int kind, int8_t d) { s_ev[n] = {1e9f, cls, d}; s_evCirc[n] = (uint8_t)circ; s_evKind[n] = (uint8_t)kind; s_evOrder[n] = &s_ev[n]; n++; };
    for (int i = 0; i < N; i++) {
        add(i, C_PETAL, K_FILL_L, 1); add(i, C_PETAL, K_FILL_R, -1);
        add(i, C_PETAL_EDGE, K_RING_LO, 1); add(i, C_PETAL_EDGE, K_RING_LI, -1); add(i, C_PETAL_EDGE, K_RING_RI, 1); add(i, C_PETAL_EDGE, K_RING_RO, -1);
        add(N + i, C_HEART, K_FILL_L, 1); add(N + i, C_HEART, K_FILL_R, -1);
        add(N + i, C_HEART_EDGE, K_RING_LO, 1); add(N + i, C_HEART_EDGE, K_RING_LI, -1); add(N + i, C_HEART_EDGE, K_RING_RI, 1); add(N + i, C_HEART_EDGE, K_RING_RO, -1);
        add(2 * N + i, C_GHOST_EDGE, K_RING_LO, 1); add(2 * N + i, C_GHOST_EDGE, K_RING_LI, -1); add(2 * N + i, C_GHOST_EDGE, K_RING_RI, 1); add(2 * N + i, C_GHOST_EDGE, K_RING_RO, -1);
    }
    s_evInit = true;
}

static int row_events(int y, Ev **ev) {
    if (!s_evInit) init_slots();
    const float yc = y + 0.5f;
    float cx[3 * N], ho[3 * N], hi[3 * N];
    for (int c = 0; c < 3 * N; c++) {
        const Circle &C = c < N ? s_geo.petals[c] : (c < 2 * N ? s_geo.heart[c - N] : s_ghost[c - 2 * N]);
        const bool on = c < N ? true : (c < 2 * N ? s_alpha[C_HEART] > 0.002f : s_alpha[C_GHOST_EDGE] > 0.002f);
        const float w = c < 2 * N ? EDGE_W : GHOST_W;
        const float dy = yc - C.y, qo = C.r * C.r - dy * dy, ri = C.r - w, qi = ri * ri - dy * dy;
        cx[c] = C.x;
        ho[c] = (on && qo > 0) ? sqrtf(qo) : -1;
        hi[c] = (ri > 0 && qi > 0) ? sqrtf(qi) : 0; // no inner circle on this row: the ring is the whole chord
    }
    for (int k = 0; k < MAX_EV; k++) {
        const int c = s_evCirc[k];
        float x = 1e9f;
        if (ho[c] >= 0) {
            switch (s_evKind[k]) {
            case K_FILL_L: case K_RING_LO: x = cx[c] - ho[c]; break;
            case K_FILL_R: case K_RING_RO: x = cx[c] + ho[c]; break;
            case K_RING_LI: x = cx[c] - hi[c]; break;
            default: x = cx[c] + hi[c]; break;
            }
        }
        s_ev[k].x = x;
    }
    for (int i = 1; i < MAX_EV; i++) { // insertion sort of pointers, nearly sorted from the previous row
        Ev *e = s_evOrder[i];
        int j = i - 1;
        while (j >= 0 && s_evOrder[j]->x > e->x) { s_evOrder[j + 1] = s_evOrder[j]; j--; }
        s_evOrder[j + 1] = e;
    }
    int n = MAX_EV;
    while (n > 0 && s_evOrder[n - 1]->x > 1e8f) n--;
    for (int i = 0; i < n; i++) ev[i] = s_evOrder[i];
    return n;
}

static void render_row(int y, int x0, int x1, lv_color_t *dst) {
    Ev *ev[MAX_EV];
    const int n = row_events(y, ev);
    const uint8_t *map = s_map + y * W;
    int8_t cnt[C_COUNT] = {0, 0, 0, 0, 0};
    int ei = 0;
    while (ei < n && ev[ei]->x <= (float)x0) { cnt[ev[ei]->cls] += ev[ei]->d; ei++; }
    float a = coverage(cnt);
    int x = x0;
    while (x <= x1) {
        const float nx = ei < n ? ev[ei]->x : 1e9f;
        if (nx >= (float)(x + 1)) { // solid run up to the pixel that holds the next crossing
            int end = nx > 1e8f ? x1 : (int)floorf(nx) - 1;
            if (end > x1) end = x1;
            const lv_color_t *lut = s_lut + (int)(a * (LEVELS - 1) + 0.5f) * 256;
            for (; x <= end; x++) dst[x] = lut[map[x]];
            continue;
        }
        float acc = 0, pos = (float)x; // pixel with crossings: exact horizontal coverage
        while (ei < n && ev[ei]->x < (float)(x + 1)) {
            acc += a * (ev[ei]->x - pos);
            pos = ev[ei]->x;
            cnt[ev[ei]->cls] += ev[ei]->d;
            ei++;
            a = coverage(cnt);
        }
        acc += a * ((float)(x + 1) - pos);
        dst[x] = s_lut[(int)(acc * (LEVELS - 1) + 0.5f) * 256 + map[x]];
        x++;
    }
}

static void bloom_event_cb(lv_event_t *e) {
    const lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_COVER_CHECK) { // we paint every pixel of our area: LVGL can skip what is under us
        lv_cover_check_info_t *info = (lv_cover_check_info_t *)lv_event_get_param(e);
        if (info->res != LV_COVER_RES_MASKED) info->res = LV_COVER_RES_COVER;
        return;
    }
    if (code != LV_EVENT_DRAW_MAIN) return;
    lv_draw_ctx_t *dc = lv_event_get_draw_ctx(e);
    lv_area_t coords, a;
    lv_obj_get_coords(s_obj, &coords);
    if (!_lv_area_intersect(&a, dc->clip_area, &coords)) return;
    const lv_coord_t stride = lv_area_get_width(dc->buf_area);
    lv_color_t *buf = (lv_color_t *)dc->buf;
    BLOOM_PROFILE_BEGIN();
    for (lv_coord_t y = a.y1; y <= a.y2; y++) {
        // dst is indexed by screen x: shift the row pointer so dst[x] lands at the right buffer column
        lv_color_t *row = buf + (y - dc->buf_area->y1) * stride - dc->buf_area->x1;
        render_row(y - coords.y1, a.x1 - coords.x1, a.x2 - coords.x1, row + coords.x1);
    }
    BLOOM_PROFILE_END((a.x2 - a.x1 + 1) * (a.y2 - a.y1 + 1));
    // the time window arc on top of the bloom
    lv_draw_arc_dsc_t arc;
    lv_draw_arc_dsc_init(&arc);
    const lv_point_t c = {(lv_coord_t)(coords.x1 + 240), (lv_coord_t)(coords.y1 + 240)};
    arc.rounded = 1;
    arc.color = CREAM;
    arc.opa = 56;
    arc.width = 2;
    lv_draw_arc(dc, &arc, &c, (uint16_t)(ARC_R + 1), (uint16_t)(270 - ARC_HALF), (uint16_t)(270 + ARC_HALF));
    if (s_arcFill > 0.01f) {
        const float h = ARC_HALF * s_arcFill;
        arc.opa = LV_OPA_COVER;
        arc.width = 4;
        arc.color = s_arcZone == 0 ? CREAM : (s_arcZone == 1 ? SAGE : CORAL);
        lv_draw_arc(dc, &arc, &c, (uint16_t)(ARC_R + 2), (uint16_t)lroundf(270 - h), (uint16_t)lroundf(270 + h));
    }
}

lv_obj_t *create(lv_obj_t *parent) {
    if (!s_map) build_tables(); // once at boot: 7 ms on the host, estimated 50 to 150 ms on the S3 (float sqrt per pixel)
    s_obj = lv_obj_create(parent);
    lv_obj_remove_style_all(s_obj); // no bg, no border: we paint everything ourselves
    lv_obj_set_size(s_obj, W, H);
    lv_obj_clear_flag(s_obj, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(s_obj, bloom_event_cb, LV_EVENT_ALL, nullptr);
    geometry(s_state, s_geo);
    frame_tables();
    s_prev = {0, 0, -1, -1};
    s_prevGhostA = s_prevHeartA = -1;
    return s_obj;
}

static void grow(lv_area_t &box, const Circle &c) {
    const lv_coord_t x1 = (lv_coord_t)floorf(c.x - c.r) - 2, y1 = (lv_coord_t)floorf(c.y - c.r) - 2;
    const lv_coord_t x2 = (lv_coord_t)ceilf(c.x + c.r) + 2, y2 = (lv_coord_t)ceilf(c.y + c.r) + 2;
    if (box.x2 < box.x1) { box = {x1, y1, x2, y2}; return; }
    if (x1 < box.x1) box.x1 = x1;
    if (y1 < box.y1) box.y1 = y1;
    if (x2 > box.x2) box.x2 = x2;
    if (y2 > box.y2) box.y2 = y2;
}

// Call at the view-model cadence (100 ms). Invalidates only the bloom's moving box, plus the arc band;
// the whole disc only when the destination's 8-step fade changes or once the bloom covers the disc anyway.
static float moved(const Geometry &a, const Geometry &b) {
    float m = fabsf(a.p - b.p) * 240;
    for (int i = 0; i < N; i++) {
        m = fmaxf(m, fmaxf(fabsf(a.petals[i].x - b.petals[i].x), fabsf(a.petals[i].y - b.petals[i].y)));
        m = fmaxf(m, fmaxf(fabsf(a.heart[i].x - b.heart[i].x), fabsf(a.heart[i].y - b.heart[i].y)));
        m = fmaxf(m, fabsf(a.petals[i].r - b.petals[i].r));
    }
    return m;
}

void update(const State &s) {
    float fill;
    int zone;
    window_arc(s, fill, zone);
    Geometry g;
    geometry(s, g);
    // settled (after the stop the turn eases out): nothing visible moves, so nothing is invalidated
    if (s_prevGhostA >= 0 && moved(g, s_geo) < 0.05f && g.ghostA == s_prevGhostA && g.heartA == s_prevHeartA &&
        fabsf(fill - s_arcFill) <= 0.001f && zone == s_arcZone)
        return;
    s_state = s;
    s_geo = g;
    frame_tables();
    lv_area_t coords;
    lv_obj_get_coords(s_obj, &coords);
    if (s_geo.ghostA != s_prevGhostA) {
        lv_obj_invalidate(s_obj);
    } else {
        lv_area_t box = {0, 0, -1, -1};
        for (int i = 0; i < N; i++) {
            grow(box, s_geo.petals[i]);
            if (s_geo.heartA > 0.002f || s_prevHeartA > 0.002f) grow(box, s_geo.heart[i]);
        }
        lv_area_t u = box;
        if (s_prev.x2 >= s_prev.x1) _lv_area_join(&u, &box, &s_prev);
        lv_area_move(&u, coords.x1, coords.y1);
        lv_obj_invalidate_area(s_obj, &u);
        s_prev = box;
        if (fabsf(fill - s_arcFill) > 0.001f || zone != s_arcZone) {
            lv_area_t band = {(lv_coord_t)(coords.x1 + 140), (lv_coord_t)coords.y1, (lv_coord_t)(coords.x1 + 340), (lv_coord_t)(coords.y1 + 40)};
            lv_obj_invalidate_area(s_obj, &band);
        }
    }
    s_prevGhostA = s_geo.ghostA;
    s_prevHeartA = s_geo.heartA;
    s_arcFill = fill;
    s_arcZone = zone;
}
#endif

#if BLOOM_NAIVE
static void arc_draw_cb(lv_event_t *e) {
    lv_draw_ctx_t *dc = lv_event_get_draw_ctx(e);
    lv_draw_arc_dsc_t arc;
    lv_draw_arc_dsc_init(&arc);
    const lv_point_t c = {240, 240};
    arc.rounded = 1;
    arc.color = CREAM;
    arc.opa = 56;
    arc.width = 2;
    lv_draw_arc(dc, &arc, &c, (uint16_t)(ARC_R + 1), (uint16_t)(270 - ARC_HALF), (uint16_t)(270 + ARC_HALF));
    if (s_arcFill > 0.01f) {
        const float h = ARC_HALF * s_arcFill;
        arc.opa = LV_OPA_COVER;
        arc.width = 4;
        arc.color = s_arcZone == 0 ? CREAM : (s_arcZone == 1 ? SAGE : CORAL);
        lv_draw_arc(dc, &arc, &c, (uint16_t)(ARC_R + 2), (uint16_t)lroundf(270 - h), (uint16_t)lroundf(270 + h));
    }
}
#endif

} // namespace bloom
