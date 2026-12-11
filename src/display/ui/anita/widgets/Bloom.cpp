// The v3 ground and Bloom, see Bloom.h. Geometry mirrors docs/design/v2 anim-bloom.js (paintBloom).
#include "Bloom.h"
#include "../theme.h"

#include <initializer_list>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#if defined(ESP_PLATFORM)
#include <esp_heap_caps.h>
#include <esp_timer.h>
extern "C" int Cache_WriteBack_Addr(uint32_t addr, uint32_t size);
#endif

namespace anita {

namespace {

// ---------------------------------------------------------------- design parameters (anim-bloom.js BLOOM)
constexpr int W = 480, H = 480, N = 7, NC = 2 * N;
constexpr float R_BUD = 64, R_OPEN = 212, GROW = 0.7f, K_BUD = 0.24f, K_OPEN = 0.74f;
constexpr float FILL_A = 0.10f, BREATH_A = 0.06f;
constexpr float SPIRAL_D = 0.50f, SPIRAL_R = 0.12f, SPIRAL_A = 0.40f;
constexpr float R_HEART = 84, HEART_P = 0.5f, HEART_A = 0.06f;
constexpr int HEART_STEPS = 8; // heart alpha steps (each one repaints the heart's chords)
constexpr float PI_F = 3.14159265358979f;
struct Scrim {
    float cx, cy, rx, ry, a;
};
constexpr Scrim HOLLOW[1] = {{240, 250, 139, 96, 0.6f}};                          // quiet: behind the hero
constexpr Scrim SHOT[2] = {{240, 304, 200, 84, 0.55f}, {240, 64, 124, 30, 0.6f}}; // brewing: pair, phase word

inline float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }

// ---------------------------------------------------------------- renderer data
constexpr int LEVELS = 32;
// 2 crossings per circle (left, right); a pixel's coverage is a running sum of signed weights.
constexpr int NSLOT = NC * 2;
constexpr int16_t PARK = 32767; // crossing absent on this row
constexpr int LEV_OFF = 256, LEV_SIZE = 2048 + LEV_OFF;
constexpr int MAX_IV = 96;
constexpr int NARROW = 160; // LVGL areas narrower than this gather their few crossings instead of sorting all

struct Circle {
    float x, y, r;
};
struct Circ {
    float cx, cy, r, r2, top, bot;
    bool on;
};
struct Frame {
    Circ c[NC];
    int16_t lambdaPetal = 0, lambdaHeart = 0;
};

uint8_t *g_map[2] = {nullptr, nullptr}; // W*H each, PSRAM: ground level (3 bits) | scrim level (2) | dither phase (3)
uint16_t *g_lut = nullptr;              // LEVELS * 256 RGB565 for the current dim, PSRAM
uint8_t *g_lev = nullptr;               // coverage sum -> level
int16_t g_w[NSLOT];                     // signed coverage weight per slot (this frame)
int16_t *g_xc = nullptr;                // H x NSLOT: last frame's crossings per row (delta path), PSRAM
uint32_t g_key[NSLOT];                  // sorted crossings as (X + 32768) << 8 | slot, kept between rows
Frame g_cur, g_prev;
int g_mapSel = 0;
float g_lutDim = -1;

void *bigAlloc(size_t n) {
#if defined(ESP_PLATFORM)
    void *p = heap_caps_malloc(n, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    return p ? p : malloc(n);
#else
    return malloc(n);
#endif
}
void *fastAlloc(size_t n) {
#if defined(ESP_PLATFORM)
    void *p = heap_caps_malloc(n, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    return p ? p : bigAlloc(n);
#else
    return malloc(n);
#endif
}
inline int64_t nowUs() {
#if defined(ESP_PLATFORM)
    return esp_timer_get_time();
#else
    return 0;
#endif
}

// 1/sqrt(x) for x > 0: two Newton steps on the bit-trick estimate (~1e-5 relative). libm's sqrtf is a call.
inline float frsqrt(float x) {
    union {
        float f;
        uint32_t i;
    } u{x};
    u.i = 0x5f3759df - (u.i >> 1);
    float y = u.f;
    y = y * (1.5f - 0.5f * x * y * y);
    y = y * (1.5f - 0.5f * x * y * y);
    return y;
}
inline int16_t fx(float v) { return static_cast<int16_t>(static_cast<int>(v * 16.0f + 16384.0f) - 16384); } // 1/16 px

// ---------------------------------------------------------------- tables
void groundRgb(float f, float *rgb) { // copper radial gradient, f = distance / 278.4
    constexpr uint32_t C[3] = {theme::COPPER_HEX, theme::GROUND_HEX, theme::RIM_HEX};
    const float s0[3] = {C[0] >> 16 & 0xFF, C[0] >> 8 & 0xFF, C[0] & 0xFF};
    const float s1[3] = {C[1] >> 16 & 0xFF, C[1] >> 8 & 0xFF, C[1] & 0xFF};
    const float s2[3] = {C[2] >> 16 & 0xFF, C[2] >> 8 & 0xFF, C[2] & 0xFF};
    const float *a = f < 0.6f ? s0 : s1, *b = f < 0.6f ? s1 : s2;
    const float t = f < 0.6f ? f / 0.6f : (f - 0.6f) / 0.4f;
    for (int i = 0; i < 3; i++)
        rgb[i] = a[i] + (b[i] - a[i]) * t;
}
uint16_t rgb565(const float *rgb, float bias) { // rounded, +-1/4 step per checker phase
    const int r = static_cast<int>(clampf(floorf(rgb[0] * 31 / 255 + 0.5f + bias), 0, 31));
    const int g = static_cast<int>(clampf(floorf(rgb[1] * 63 / 255 + 0.5f + bias), 0, 63));
    const int b = static_cast<int>(clampf(floorf(rgb[2] * 31 / 255 + 0.5f + bias), 0, 31));
    return static_cast<uint16_t>(r << 11 | g << 5 | b);
}
// Soft radial falloff of the destination-out scrims (prototype: a at the centre, 0.75 a at half, 0 at the edge).
float scrimAt(const Scrim *list, int n, float x, float y) {
    float keep = 1;
    for (int i = 0; i < n; i++) {
        const Scrim &s = list[i];
        const float ex = (x - s.cx) / s.rx, ey = (y - s.cy) / s.ry, e = sqrtf(ex * ex + ey * ey);
        float v = 0;
        if (e < 0.5f)
            v = s.a * (1 - 0.5f * e);
        else if (e < 1)
            v = s.a * 0.75f * (1 - (e - 0.5f) / 0.5f);
        keep *= 1 - v;
    }
    return 1 - keep;
}

void buildLut(float dim) {
    if (g_lutDim == dim)
        return;
    g_lutDim = dim;
    const float keep = 1 - dim;
    const float cream[3] = {0xF6, 0xE8, 0xD8};
    for (int lv = 0; lv < LEVELS; lv++) {
        for (int m = 0; m < 256; m++) {
            float rgb[3];
            groundRgb((m >> 5) / 7.0f, rgb);
            const float a = static_cast<float>(lv) / (LEVELS - 1) * (1 - ((m >> 3) & 3) / 3.0f);
            for (int i = 0; i < 3; i++)
                rgb[i] = (rgb[i] + (cream[i] - rgb[i]) * a) * keep;
            // an 8-phase ordered dither of the RGB565 rounding (-7/16 .. +7/16 of a step): a slow gradient such as
            // the ground otherwise steps a whole red or blue level at once, which reads as rings
            g_lut[lv * 256 + m] = rgb565(rgb, ((m & 7) + 0.5f) / 8.0f - 0.5f);
        }
    }
}

bool buildTables() {
    if (g_lut)
        return true;
    static const uint8_t bayer[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
    g_map[0] = static_cast<uint8_t *>(bigAlloc(W * H));
    g_map[1] = static_cast<uint8_t *>(bigAlloc(W * H));
    // PSRAM: the 16 KB table stays in the data cache while it is used, and internal RAM is what Wi-Fi, the web
    // server and MQTT live on (with it internal, a page load in a browser ran the network out of memory)
    g_lut = static_cast<uint16_t *>(bigAlloc(LEVELS * 256 * sizeof(uint16_t)));
    g_lev = static_cast<uint8_t *>(fastAlloc(LEV_SIZE));
    g_xc = static_cast<int16_t *>(bigAlloc(H * NSLOT * sizeof(int16_t)));
    if (!g_map[0] || !g_map[1] || !g_lut || !g_lev || !g_xc)
        return false;
    for (int y = 0; y < H; y++) {
        for (int x = 0; x < W; x++) {
            const float dither = (bayer[y & 3][x & 3] + 0.5f) / 16.0f;
            const float dx = x + 0.5f - 240, dy = y + 0.5f - 220.8f;
            const float f = clampf(sqrtf(dx * dx + dy * dy) / 278.4f, 0, 1);
            const int g = static_cast<int>(clampf(floorf(f * 7 + dither), 0, 7));
            const int q = static_cast<int>(clampf(floorf(scrimAt(HOLLOW, 1, x + 0.5f, y + 0.5f) * 3 + dither), 0, 3));
            const int s = static_cast<int>(clampf(floorf(scrimAt(SHOT, 2, x + 0.5f, y + 0.5f) * 3 + dither), 0, 3));
            const int d = bayer[(y + 1) & 3][(x + 2) & 3] >> 1; // a shifted copy, so it does not follow g's
            g_map[0][y * W + x] = static_cast<uint8_t>(g << 5 | q << 3 | d);
            g_map[1][y * W + x] = static_cast<uint8_t>(g << 5 | s << 3 | d);
        }
    }
    buildLut(0);
    for (int s = 0; s < LEV_SIZE; s++) {
        const float cov = s <= LEV_OFF ? 0 : 1 - expf(-(s - LEV_OFF) / 256.0f);
        g_lev[s] = static_cast<uint8_t>(fminf(LEVELS - 1, cov * (LEVELS - 1) + 0.5f));
    }
    for (int i = 0; i < NSLOT; i++)
        g_key[i] = static_cast<uint32_t>(PARK + 32768) << 8 | i;
    return true;
}

// ---------------------------------------------------------------- geometry
void layout(float p, float reach, float rot, Circle *out) {
    const float k = K_BUD + (K_OPEN - K_BUD) * p;
    const float r = reach / (1 + k), d = k * r;
    const float u = powf(1 - p, 1.5f);
    for (int i = 0; i < N; i++) {
        const float f = static_cast<float>(i) / (N - 1);
        const float di = d * (1 - u * f * SPIRAL_D), ri = r * (1 - u * f * SPIRAL_R);
        const float a = rot + i * 2 * PI_F / N - PI_F / 2 + u * f * SPIRAL_A;
        out[i] = {240 + di * cosf(a), 240 + di * sinf(a), ri};
    }
}

int16_t lambdaOf(float a) { return a <= 0.002f ? 0 : static_cast<int16_t>(-logf(1 - a) * 256 + 0.5f); }

void setCirc(Circ &c, const Circle &k, bool on) {
    c.cx = k.x;
    c.cy = k.y;
    c.r = k.r;
    c.r2 = k.r * k.r;
    c.top = k.y - k.r;
    c.bot = k.y + k.r;
    c.on = on;
}

void buildFrame(const Bloom::Params &s, Frame &f) {
    const float p = clampf(s.p, 0, 1);
    const float m = s.swell * (1 + BREATH_A * clampf(s.breath, 0, 1));
    const float reach = (R_BUD + (R_OPEN - R_BUD) * powf(p, GROW)) * m;
    Circle petals[N], heart[N];
    layout(p, reach, s.rot, petals);
    layout(HEART_P, R_HEART * m, -0.6f * s.rot + PI_F / N, heart);
    const bool on = s.alpha > 0.003f;
    f.lambdaPetal = on ? lambdaOf(s.fill * s.alpha) : 0;
    const float hk = roundf(clampf(p * 1.6f, 0, 1) * HEART_STEPS) / HEART_STEPS;
    f.lambdaHeart = on && s.heart ? lambdaOf(HEART_A * s.alpha * hk * (s.fill / FILL_A)) : 0;
    for (int i = 0; i < N; i++) {
        setCirc(f.c[i], petals[i], f.lambdaPetal > 0);
        setCirc(f.c[N + i], heart[i], f.lambdaHeart > 0);
    }
}

void setWeights(const Frame &f) {
    for (int c = 0; c < NC; c++) {
        const int16_t l = c < N ? f.lambdaPetal : f.lambdaHeart;
        g_w[c * 2] = l;
        g_w[c * 2 + 1] = static_cast<int16_t>(-l);
    }
}

// Crossings of every circle on row y (1/16 px), PARK where the row misses the circle. With a window [xa, xb],
// circles entirely left or right of it are parked too.
void rowCrossings(const Frame &f, int y, int16_t *X, float xa = -1e9f, float xb = 1e9f) {
    const float yc = y + 0.5f;
    for (int c = 0; c < NC; c++) {
        const Circ &C = f.c[c];
        int16_t *x = X + c * 2;
        if (!C.on || yc <= C.top || yc >= C.bot || C.cx + C.r < xa || C.cx - C.r > xb) {
            x[0] = x[1] = PARK;
            continue;
        }
        const float dy = yc - C.cy, q = C.r2 - dy * dy;
        const float h = q > 0 ? q * frsqrt(q) : 0;
        x[0] = fx(C.cx - h);
        x[1] = fx(C.cx + h);
    }
}

inline uint32_t keyOf(int x, int slot) { return static_cast<uint32_t>(x + 32768) << 8 | static_cast<uint32_t>(slot); }
inline int keyX(uint32_t k) { return static_cast<int>(k >> 8) - 32768; }

// Refreshes g_key from X (keeping last row's order, nearly sorted) and insertion-sorts it; returns the live count.
int sortSlots(const int16_t *X) {
    uint32_t *k = g_key;
    for (int i = 0; i < NSLOT; i++) {
        const uint32_t s = k[i] & 255;
        k[i] = keyOf(X[s], static_cast<int>(s));
    }
    for (int i = 1; i < NSLOT; i++) {
        const uint32_t v = k[i];
        int j = i - 1;
        while (j >= 0 && k[j] > v) {
            k[j + 1] = k[j];
            j--;
        }
        k[j + 1] = v;
    }
    int n = NSLOT;
    while (n > 0 && keyX(k[n - 1]) == PARK)
        n--;
    return n;
}

struct Iv {
    int16_t a, b;
};

// Fills the pixels of the sorted, disjoint intervals iv on one row, walking the sorted crossing keys [0, n) from
// coverage sum S. dst and map are indexed by field x.
void sweep(const uint32_t *key, int n, int S, const Iv *iv, int nIv, uint16_t *dst, const uint8_t *map) {
    int k = 0;
    const uint8_t *lev = g_lev;
    const int16_t *w = g_w;
    for (int i = 0; i < nIv; i++) {
        const int a = iv[i].a, b = iv[i].b;
        const uint32_t a16 = keyOf(a << 4, 0);
        while (k < n && key[k] < a16)
            S += w[key[k++] & 255];
        int x = a;
        while (x <= b) {
            const int nx = k < n ? keyX(key[k]) : 32767;
            const int npx = nx >> 4;
            if (npx > x) { // solid run up to the pixel holding the next crossing
                const int end = npx - 1 < b ? npx - 1 : b;
                const uint16_t *L = g_lut + (lev[S < 0 ? 0 : S] << 8);
                for (; x <= end; x++)
                    dst[x] = L[map[x]];
                continue;
            }
            int pos = x << 4, acc = 0, l = lev[S < 0 ? 0 : S];
            const int x16 = pos + 16;
            while (k < n && keyX(key[k]) < x16) {
                const int cx = keyX(key[k]);
                acc += l * (cx - pos);
                pos = cx;
                S += w[key[k++] & 255];
                l = lev[S < 0 ? 0 : S];
            }
            acc += l * (x16 - pos);
            dst[x] = g_lut[((acc + 8) >> 4) << 8 | map[x]];
            x++;
        }
    }
}

// 480-bit row mask of changed pixels, read back as runs (gaps under 4 px merged).
inline void setBits(uint32_t *m, int a, int b) {
    if (a < 0)
        a = 0;
    if (b > W - 1)
        b = W - 1;
    if (a > b)
        return;
    const int wa = a >> 5, wb = b >> 5;
    const uint32_t ma = ~0u << (a & 31), mb = ~0u >> (31 - (b & 31));
    if (wa == wb) {
        m[wa] |= ma & mb;
        return;
    }
    m[wa] |= ma;
    for (int w = wa + 1; w < wb; w++)
        m[w] = ~0u;
    m[wb] |= mb;
}

constexpr int MASK_WORDS = (W + 31) / 32;

// Marks the changed pixels: per slot the span between the old and new crossing; the whole chord when the row enters
// or leaves a circle; all heart chords when the heart alpha stepped.
bool diffBits(const int16_t *Xo, const int16_t *Xn, bool heartAll, uint32_t *m) {
    bool any = false;
    for (int c = 0; c < NC; c++) {
        const int16_t *o = Xo + c * 2, *v = Xn + c * 2;
        if (heartAll && c >= N) {
            if (o[0] != PARK) {
                setBits(m, o[0] >> 4, o[1] >> 4);
                any = true;
            }
            if (v[0] != PARK) {
                setBits(m, v[0] >> 4, v[1] >> 4);
                any = true;
            }
            continue;
        }
        if (o[0] == v[0] && o[1] == v[1])
            continue;
        any = true;
        if (o[0] == PARK || v[0] == PARK) {
            const int16_t *e = o[0] == PARK ? v : o;
            setBits(m, e[0] >> 4, e[1] >> 4);
            continue;
        }
        for (int k = 0; k < 2; k++)
            if (o[k] != v[k])
                setBits(m, (o[k] < v[k] ? o[k] : v[k]) >> 4, (o[k] < v[k] ? v[k] : o[k]) >> 4);
    }
    return any;
}

int maskRuns(const uint32_t *m, Iv *out) {
    int n = 0;
    for (int w = 0; w < MASK_WORDS; w++) {
        uint32_t bits = m[w];
        while (bits) {
            const int s = __builtin_ctz(bits);
            const uint32_t run = ~(bits >> s);
            const int len = run ? __builtin_ctz(run) : 32 - s;
            const int a = (w << 5) + s, b = a + len - 1;
            if (n > 0 && a <= out[n - 1].b + 4)
                out[n - 1].b = static_cast<int16_t>(b);
            else if (n < MAX_IV)
                out[n++] = {static_cast<int16_t>(a), static_cast<int16_t>(b)};
            bits = (s + len >= 32) ? 0 : (bits & (~0u << (s + len)));
        }
    }
    return n;
}

void growBox(lv_area_t &box, const Circ &c) {
    if (!c.on)
        return;
    const lv_coord_t x1 = static_cast<lv_coord_t>(floorf(c.cx - c.r)) - 1, y1 = static_cast<lv_coord_t>(floorf(c.top)) - 1;
    const lv_coord_t x2 = static_cast<lv_coord_t>(ceilf(c.cx + c.r)) + 1, y2 = static_cast<lv_coord_t>(ceilf(c.bot)) + 1;
    if (box.x2 < box.x1) {
        box = {x1, y1, x2, y2};
        return;
    }
    box.x1 = LV_MIN(box.x1, x1);
    box.y1 = LV_MIN(box.y1, y1);
    box.x2 = LV_MAX(box.x2, x2);
    box.y2 = LV_MAX(box.y2, y2);
}

bool sameGeometry(const Frame &a, const Frame &b) {
    if (a.lambdaPetal != b.lambdaPetal || a.lambdaHeart != b.lambdaHeart)
        return false;
    for (int c = 0; c < NC; c++)
        if (a.c[c].on != b.c[c].on ||
            (a.c[c].on && (fabsf(a.c[c].cx - b.c[c].cx) > 0.02f || fabsf(a.c[c].cy - b.c[c].cy) > 0.02f ||
                           fabsf(a.c[c].r2 - b.c[c].r2) > 0.5f)))
            return false;
    return true;
}

} // namespace

// ---------------------------------------------------------------- object
lv_obj_t *Bloom::create(lv_obj_t *parent) {
    buildTables();
    obj_ = lv_obj_create(parent);
    lv_obj_remove_style_all(obj_);
    lv_obj_set_pos(obj_, 0, 0);
    lv_obj_set_size(obj_, W, H);
    lv_obj_clear_flag(obj_, static_cast<lv_obj_flag_t>(LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE));
    lv_obj_add_event_cb(obj_, eventCb, LV_EVENT_ALL, this);
    params_ = Params();
    params_.alpha = 0;
    buildFrame(params_, g_cur);
    g_prev = g_cur;
    setWeights(g_cur);
    primed_ = false;
    return obj_;
}

void Bloom::setProtected(const lv_area_t *areas, int count) {
    protCount_ = static_cast<uint8_t>(LV_MIN(count, static_cast<int>(sizeof prot_ / sizeof prot_[0])));
    memcpy(prot_, areas, protCount_ * sizeof(lv_area_t));
}

void Bloom::invalidateAll() {
    if (obj_)
        lv_obj_invalidate(obj_);
    primeCache();
}

void Bloom::eventCb(lv_event_t *e) {
    auto *self = static_cast<Bloom *>(lv_event_get_user_data(e));
    const lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_COVER_CHECK) { // every pixel is painted: LVGL skips what lies below
        auto *info = static_cast<lv_cover_check_info_t *>(lv_event_get_param(e));
        if (info->res != LV_COVER_RES_MASKED)
            info->res = LV_COVER_RES_COVER;
    } else if (code == LV_EVENT_DRAW_MAIN) {
        self->draw(lv_event_get_draw_ctx(e));
    }
}

// LVGL path: repaint the clip area with the current frame.
void Bloom::draw(lv_draw_ctx_t *dc) {
    if (!g_lut)
        return;
    lv_area_t coords, a;
    lv_obj_get_coords(obj_, &coords);
    if (!_lv_area_intersect(&a, dc->clip_area, &coords))
        return;
    const lv_coord_t stride = lv_area_get_width(dc->buf_area);
    auto *buf = reinterpret_cast<uint16_t *>(dc->buf);
    const uint8_t *map = g_map[g_mapSel];
    int16_t X[NSLOT];
    const Iv iv = {static_cast<int16_t>(a.x1 - coords.x1), static_cast<int16_t>(a.x2 - coords.x1)};
    const bool narrow = iv.b - iv.a + 1 < NARROW;
    const int a16 = iv.a << 4, b16 = (iv.b + 1) << 4;
    for (lv_coord_t y = a.y1; y <= a.y2; y++) {
        const int ly = y - coords.y1;
        uint16_t *row = buf + (y - dc->buf_area->y1) * stride - dc->buf_area->x1 + coords.x1;
        if (!narrow) {
            rowCrossings(g_cur, ly, X);
            const int n = sortSlots(X);
            sweep(g_key, n, LEV_OFF, &iv, 1, row, map + ly * W);
            continue;
        }
        uint32_t loc[NSLOT];
        int n = 0, S = LEV_OFF;
        rowCrossings(g_cur, ly, X, static_cast<float>(iv.a), static_cast<float>(iv.b + 1));
        for (int k = 0; k < NSLOT; k++) {
            const int v = X[k];
            if (v < a16)
                S += g_w[k];
            else if (v < b16) {
                const uint32_t key = keyOf(v, k);
                int j = n++;
                while (j > 0 && loc[j - 1] > key) {
                    loc[j] = loc[j - 1];
                    j--;
                }
                loc[j] = key;
            }
        }
        sweep(loc, n, S, &iv, 1, row, map + ly * W);
    }
}

void Bloom::primeCache() {
    if (!g_xc)
        return;
    for (int y = 0; y < H; y++)
        rowCrossings(g_cur, y, g_xc + y * NSLOT);
    primed_ = true;
}

void Bloom::update(const Params &params) {
    const int64_t t0 = nowUs();
    stats_ = Stats();
    if (!obj_ || !g_lut)
        return;
    const int mapSel = params.shotScrims ? 1 : 0;
    const bool look = mapSel != g_mapSel || params.dim != g_lutDim;
    params_ = params;
    Frame next;
    buildFrame(params, next);
    if (primed_ && !look && sameGeometry(next, g_cur)) {
        stats_.us = static_cast<uint32_t>(nowUs() - t0);
        return;
    }
    const bool full = !primed_ || look || next.lambdaPetal != g_cur.lambdaPetal;
    const bool heartAll = next.lambdaHeart != g_cur.lambdaHeart;
    g_prev = g_cur;
    g_cur = next;
    setWeights(g_cur);
    g_mapSel = mapSel;
    buildLut(params.dim);
    if (full) {
        lv_obj_invalidate(obj_);
        primeCache();
        stats_.full = true;
    } else if (fb_) {
        deltaPass(heartAll);
    } else {
        lv_area_t box = {0, 0, -1, -1};
        for (int c = 0; c < NC; c++) {
            growBox(box, g_cur.c[c]);
            growBox(box, g_prev.c[c]);
        }
        if (box.x2 >= box.x1)
            lv_obj_invalidate_area(obj_, &box);
        if (g_xc)
            primeCache();
    }
    stats_.us = static_cast<uint32_t>(nowUs() - t0);
}

// Delta path: rewrite only the pixels whose coverage changed between g_prev and g_cur, straight into the frame
// buffer; pixels under protected areas are left to LVGL (invalidated) so the widgets there are redrawn on top.
void Bloom::deltaPass(bool heartAll) {
    lv_area_t coords;
    lv_obj_get_coords(obj_, &coords);
    float top = 1e9f, bot = -1e9f;
    for (int c = 0; c < NC; c++) {
        for (const Frame *f : {&g_prev, &g_cur}) {
            if (!f->c[c].on)
                continue;
            top = fminf(top, f->c[c].top);
            bot = fmaxf(bot, f->c[c].bot);
        }
    }
    if (bot < top)
        return;
    const int y0 = LV_MAX(0, static_cast<int>(floorf(top)) - 1);
    const int y1 = LV_MIN(H - 1, static_cast<int>(ceilf(bot)) + 1);
    const int np = protCount_;
    for (int i = 0; i < np; i++)
        protDirty_[i] = {0, 0, -1, -1};
    const uint8_t *map = g_map[g_mapSel];
    int16_t Xo[NSLOT], Xn[NSLOT];
    Iv iv[MAX_IV], wr[MAX_IV + 8];
    int touched0 = H, touched1 = -1;
    uint32_t px = 0;
    uint8_t act[64];
    int na = 0, actUntil = -1; // active protected areas of the current row, valid while y < actUntil
    for (int y = y0; y <= y1; y++) {
        uint32_t m[MASK_WORDS] = {};
        int16_t *xc = g_xc + y * NSLOT; // last frame's crossings
        memcpy(Xo, xc, sizeof Xo);
        rowCrossings(g_cur, y, Xn);
        if (memcmp(Xo, Xn, sizeof Xn) == 0 && !heartAll)
            continue;
        memcpy(xc, Xn, sizeof Xn);
        const int nIv = diffBits(Xo, Xn, heartAll, m) ? maskRuns(m, iv) : 0;
        if (nIv == 0)
            continue;
        if (y >= actUntil) { // the set only changes where an area starts or ends
            na = 0;
            actUntil = H;
            for (int k = 0; k < np; k++) {
                if (y >= prot_[k].y1 - coords.y1 && y <= prot_[k].y2 - coords.y1) {
                    act[na++] = static_cast<uint8_t>(k);
                    actUntil = LV_MIN(actUntil, prot_[k].y2 - coords.y1 + 1);
                } else if (prot_[k].y1 - coords.y1 > y) {
                    actUntil = LV_MIN(actUntil, prot_[k].y1 - coords.y1);
                }
            }
        }
        // cut protected areas out of the intervals; what falls inside them goes to LVGL
        int nWr = 0;
        for (int i = 0; i < nIv; i++) {
            int a = iv[i].a;
            const int b = iv[i].b;
            while (a <= b) {
                int cutA = b + 1, cutB = b, hit = -1;
                for (int q = 0; q < na; q++) {
                    const int k = act[q];
                    const int px1 = prot_[k].x1 - coords.x1, px2 = prot_[k].x2 - coords.x1;
                    if (px2 < a || px1 > b)
                        continue;
                    const int pa = LV_MAX(a, px1);
                    if (pa < cutA) {
                        cutA = pa;
                        cutB = LV_MIN(b, px2);
                        hit = k;
                    }
                }
                if (cutA > a && nWr < MAX_IV + 8)
                    wr[nWr++] = {static_cast<int16_t>(a), static_cast<int16_t>(cutA - 1)};
                if (hit < 0)
                    break;
                lv_area_t &D = protDirty_[hit];
                if (D.x2 < D.x1)
                    D = {static_cast<lv_coord_t>(cutA), static_cast<lv_coord_t>(y), static_cast<lv_coord_t>(cutB),
                         static_cast<lv_coord_t>(y)};
                else {
                    D.x1 = LV_MIN(D.x1, cutA);
                    D.x2 = LV_MAX(D.x2, cutB);
                    D.y2 = y;
                }
                a = cutB + 1;
            }
        }
        if (nWr == 0)
            continue;
        const int n = sortSlots(Xn);
        static uint16_t rowBuf[W]; // rotated: the row is composed here, then laid reversed into the mirrored row
        uint16_t *dst = fbRotated_ ? rowBuf : fb_ + (coords.y1 + y) * W + coords.x1;
        sweep(g_key, n, LEV_OFF, wr, nWr, dst, map + y * W);
        for (int i = 0; i < nWr; i++) {
            if (sprCount_)
                composite(coords.y1 + y, wr[i].a, wr[i].b, dst);
            px += wr[i].b - wr[i].a + 1;
        }
        if (fbRotated_) {
            uint16_t *row = fb_ + (H - 1 - (coords.y1 + y)) * W + (W - 1 - coords.x1);
            for (int i = 0; i < nWr; i++)
                for (int x = wr[i].a; x <= wr[i].b; x++)
                    row[-x] = rowBuf[x];
        }
        touched0 = LV_MIN(touched0, y);
        touched1 = y;
    }
#if defined(ESP_PLATFORM)
    if (touched1 >= touched0) { // the panel DMA reads PSRAM, not the cache
        const int r0 = fbRotated_ ? H - 1 - (coords.y1 + touched1) : coords.y1 + touched0;
        Cache_WriteBack_Addr(reinterpret_cast<uint32_t>(fb_ + r0 * W),
                             static_cast<uint32_t>((touched1 - touched0 + 1) * W * 2));
    }
#endif
    for (int i = 0; i < np; i++) {
        if (protDirty_[i].x2 < protDirty_[i].x1)
            continue;
        lv_area_t d = protDirty_[i];
        lv_area_move(&d, coords.x1, coords.y1);
        lv_obj_invalidate_area(obj_, &d);
        stats_.invalidated++;
    }
    stats_.deltaPx = px;
}

// ---------------------------------------------------------------- overlay sprites
namespace {
uint16_t *g_scratch = nullptr; // sprite renders on black and on white, PSRAM
uint32_t g_scratchCap = 0;

// Renders obj (and its children) into buf over area with the display's own draw context, as LVGL's snapshot does.
void renderInto(lv_obj_t *obj, uint16_t *buf, lv_area_t area) {
    lv_disp_t *disp = lv_obj_get_disp(obj);
    auto *ctx = static_cast<lv_draw_ctx_t *>(lv_mem_alloc(disp->driver->draw_ctx_size));
    if (!ctx)
        return;
    lv_memset_00(ctx, disp->driver->draw_ctx_size);
    disp->driver->draw_ctx_init(disp->driver, ctx);
    lv_area_t clip = area;
    ctx->buf = buf;
    ctx->buf_area = &area;
    ctx->clip_area = &clip;
    lv_disp_t *ori = _lv_refr_get_disp_refreshing();
    _lv_refr_set_disp_refreshing(disp);
    lv_obj_redraw(ctx, obj);
    if (ctx->wait_for_finish)
        ctx->wait_for_finish(ctx);
    _lv_refr_set_disp_refreshing(ori);
    disp->driver->draw_ctx_deinit(disp->driver, ctx);
    lv_mem_free(ctx);
}
} // namespace

void Bloom::setSprites(const SpriteRef *refs, int count) {
    count = LV_MIN(count, 16);
    // keep the copies of widgets that stay, by object
    Sprite next[16] = {};
    for (int i = 0; i < count; i++) {
        next[i].obj = refs[i].obj;
        next[i].area = {0, 0, -1, -1};
        for (int k = 0; k < sprCount_; k++)
            if (spr_[k].obj == refs[i].obj) {
                next[i] = spr_[k];
                spr_[k].obj = nullptr;
                spr_[k].px = nullptr;
                break;
            }
        if (next[i].px == nullptr || next[i].sig != refs[i].sig) {
            next[i].sig = refs[i].sig;
            if (!capture(next[i]))
                next[i].area = {0, 0, -1, -1};
        }
    }
    for (int k = 0; k < sprCount_; k++)
        free(spr_[k].px);
    memcpy(spr_, next, sizeof next);
    sprCount_ = static_cast<uint8_t>(count);
}

// Premultiplied copy: a label without background is rendered once on black (alpha = green / text green), anything
// else twice, on black (= colour x alpha) and on white (alpha from the difference).
bool Bloom::capture(Sprite &s) {
    lv_obj_update_layout(s.obj);
    lv_area_t a;
    lv_obj_get_coords(s.obj, &a);
    const lv_coord_t ext = _lv_obj_get_ext_draw_size(s.obj);
    lv_area_increase(&a, ext, ext);
    const lv_area_t screen = {0, 0, W - 1, H - 1};
    if (lv_obj_has_flag(s.obj, LV_OBJ_FLAG_HIDDEN) || !_lv_area_intersect(&a, &a, &screen)) {
        s.area = {0, 0, -1, -1};
        return true;
    }
    const uint32_t n = lv_area_get_size(&a);
    const bool label = lv_obj_check_type(s.obj, &lv_label_class) && lv_obj_get_style_bg_opa(s.obj, LV_PART_MAIN) == LV_OPA_TRANSP;
    const uint32_t need = label ? n : 2 * n;
    if (need > g_scratchCap) {
        free(g_scratch);
        g_scratch = static_cast<uint16_t *>(bigAlloc(need * 2));
        g_scratchCap = g_scratch ? need : 0;
        if (!g_scratch)
            return false;
    }
    uint16_t *bk = g_scratch, *wt = g_scratch + n;
    memset(bk, 0x00, n * 2);
    renderInto(s.obj, bk, a);
    int textG = 63;
    if (label) {
        textG = (lv_color_to16(lv_obj_get_style_text_color(s.obj, LV_PART_MAIN)) >> 5) & 63;
        if (textG == 0)
            textG = 1;
    } else {
        memset(wt, 0xFF, n * 2);
        renderInto(s.obj, wt, a);
    }
    if (n > s.cap) {
        free(s.px);
        s.px = static_cast<uint16_t *>(bigAlloc(n * 3));
        s.cap = s.px ? n : 0;
        if (!s.px)
            return false;
    }
    s.a = reinterpret_cast<uint8_t *>(s.px + s.cap);
    uint8_t alpha[64];
    for (int g = 0; g < 64; g++)
        alpha[g] = static_cast<uint8_t>(LV_MIN(32, (g * 32 + textG / 2) / textG));
    for (uint32_t i = 0; i < n; i++) {
        int al;
        if (label) {
            al = alpha[(bk[i] >> 5) & 63];
        } else {
            const int gb = (bk[i] >> 5) & 63, gw = (wt[i] >> 5) & 63;
            al = ((63 - (gw - gb)) * 32 + 31) / 63;
        }
        s.a[i] = static_cast<uint8_t>(al < 0 ? 0 : (al > 32 ? 32 : al));
        s.px[i] = bk[i];
    }
    s.area = a;
    return true;
}

// dst (one field row, indexed by x) = copy + field x (1 - alpha) on [x0, x1] of screen row y.
void Bloom::composite(int y, int x0, int x1, uint16_t *dst) const {
    for (int i = 0; i < sprCount_; i++) {
        const Sprite &s = spr_[i];
        if (s.area.x2 < s.area.x1 || y < s.area.y1 || y > s.area.y2 || x1 < s.area.x1 || x0 > s.area.x2)
            continue;
        const int a = LV_MAX(x0, s.area.x1), b = LV_MIN(x1, s.area.x2);
        const int w = s.area.x2 - s.area.x1 + 1, off = (y - s.area.y1) * w - s.area.x1;
        const uint16_t *px = s.px + off;
        const uint8_t *al = s.a + off;
        for (int x = a; x <= b; x++) {
            const uint32_t k = al[x];
            if (k == 0)
                continue;
            if (k >= 32) {
                dst[x] = px[x];
                continue;
            }
            uint32_t f = dst[x]; // 565 spread so one multiply scales all three channels by (32 - k) / 32
            f = (f | (f << 16)) & 0x07E0F81Fu;
            f = ((f * (32 - k)) >> 5) & 0x07E0F81Fu;
            dst[x] = static_cast<uint16_t>(px[x] + (f | (f >> 16)));
        }
    }
}

} // namespace anita
