// Bloom brewing field, see BloomField.h. Geometry mirrors docs/design/v2 anim-bloom.js.
#ifdef ANITA_ANIM_BENCH
#include "BloomField.h"
#ifdef ANITA_FAST_ARCS
#include "../widgets/FastArc.h"
#endif

#include <initializer_list>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#if defined(ESP_PLATFORM)
#include <esp_cpu.h>
#include <esp_heap_caps.h>
#include <esp_timer.h>
extern "C" int Cache_WriteBack_Addr(uint32_t addr, uint32_t size);
#define BF_CC() esp_cpu_get_ccount()
#else
#define BF_CC() 0u
#endif

namespace anita {

namespace {

// ---------------------------------------------------------------- design parameters (anim-bloom.js)
constexpr int W = 480, H = 480, N = 7, NC = 3 * N;
constexpr float R_BUD = 64, R_OPEN = 240, GROW = 0.7f, K_BUD = 0.24f, K_OPEN = 0.74f;
constexpr float FILL_A = 0.09f, EDGE_A = 0.16f, EDGE_W = 1.5f, GHOST_A = 0.10f, GHOST_W = 1.25f;
constexpr float TURN_DEG = 1.2f, BREATH_T = 4.0f, BREATH_A = 0.08f;
constexpr float SPIRAL_D = 0.50f, SPIRAL_R = 0.12f, SPIRAL_A = 0.40f;
constexpr float R_HEART = 84, HEART_P = 0.5f, HEART_A = 0.06f, HEART_EDGE_A = EDGE_A * 1.4f;
constexpr int HEART_STEPS = 8, GHOST_STEPS = 8; // alpha steps (each one repaints the field once)
constexpr float ARC_R = 228, ARC_HALF = 24;
struct Scrim {
    float cx, cy, rx, ry, a;
};
constexpr Scrim SCRIMS[2] = {{240, 362, 170, 58, 0.78f}, {240, 55, 140, 30, 0.70f}};
constexpr float PI_F = 3.14159265358979f;
const lv_area_t ARC_BOX = {142, 4, 338, 42}; // the window arc with its caps

const lv_color_t CREAM = LV_COLOR_MAKE(0xF6, 0xE8, 0xD8);
const lv_color_t SAGE = LV_COLOR_MAKE(0xCD, 0xE3, 0xB2);
const lv_color_t CORAL = LV_COLOR_MAKE(0xFF, 0xC3, 0xB0);

inline float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
inline float smoothf(float a, float b, float v) {
    const float x = clampf((v - a) / (b - a), 0, 1);
    return x * x * (3 - 2 * x);
}

// ---------------------------------------------------------------- renderer data
enum Cls : uint8_t { C_PETAL, C_HEART, C_PETAL_EDGE, C_HEART_EDGE, C_GHOST_EDGE, C_COUNT };
constexpr int LEVELS = 32;
// 4 crossings per circle: outer left, inner left, inner right, outer right. For petals and heart the fill and the
// edge ring share the outer crossings (weight fill + edge), so a pixel's coverage is a running sum of weights.
constexpr int NSLOT = NC * 4;
constexpr int16_t PARK = 32767; // crossing absent on this row
constexpr int LEV_OFF = 256, LEV_SIZE = 2048 + LEV_OFF;
constexpr int MAX_IV = 96;
constexpr int NARROW = 160; // LVGL areas narrower than this gather their few crossings instead of sorting all

struct Circle {
    float x, y, r;
};
struct Circ { // per frame, per circle
    float cx, cy, r, r2, ri2, d, top, bot; // d = r2 - ri2
    bool on;
};
struct Frame {
    Circ c[NC];
    int16_t lambda[C_COUNT]; // -ln(1 - alpha) * 256 per class
    float p = 0;
};

uint8_t *g_map = nullptr;  // W*H, PSRAM: ground level (4 bits) | scrim level (3 bits) | checker phase (1 bit)
uint16_t *g_lut = nullptr; // LEVELS * 256 RGB565, internal RAM
uint8_t *g_lev = nullptr;  // coverage sum -> level, internal RAM
int16_t g_w[NSLOT];        // signed coverage weight per slot (this frame)
int16_t *g_xc = nullptr;   // H x (2N x 4): last delta frame's crossings of the moving circles, PSRAM
uint32_t g_key[NSLOT];     // sorted crossings as (X + 32768) << 8 | slot, kept between rows (nearly sorted input)
Frame g_cur, g_prev;
Circle g_ghost[N];
float g_arcFill = 0;
int g_arcZone = 0;
BloomField *g_self = nullptr;
uint16_t *g_scratch = nullptr; // sprite renders on black and on white, PSRAM
uint32_t g_scratchCap = 0;
lv_area_t g_arcBands[16];
int g_arcBandCount = 0;
uint32_t g_prof[BloomField::PROF_SLOTS]; // bench profile, CPU cycles per stage
#define BF_PROF(slot, stmt)                                                                                            \
    do {                                                                                                               \
        const uint32_t c0_ = BF_CC();                                                                                  \
        stmt;                                                                                                          \
        g_prof[slot] += BF_CC() - c0_;                                                                                 \
    } while (0)

void *bigAlloc(size_t n) {
#if defined(ESP_PLATFORM)
    return heap_caps_malloc(n, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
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
inline float fsqrt(float x) { return x * frsqrt(x); }
inline int16_t fx(float v) { return static_cast<int16_t>(static_cast<int>(v * 16.0f + 16384.0f) - 16384); } // 1/16 px, floor

// ---------------------------------------------------------------- tables (once)
void groundRgb(float f, float *rgb) { // copper radial gradient, f = distance / 278.4
    const float s0[3] = {0x8C, 0x4A, 0x2C}, s1[3] = {0x84, 0x43, 0x2A}, s2[3] = {0x6A, 0x30, 0x18};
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
float scrimAt(float x, float y) {
    float keep = 1;
    for (const Scrim &s : SCRIMS) {
        const float ex = (x - s.cx) / s.rx, ey = (y - s.cy) / s.ry, e = sqrtf(ex * ex + ey * ey);
        float v = 0;
        if (e < 0.55f)
            v = s.a * (1 - 0.28f * e / 0.55f);
        else if (e < 1)
            v = s.a * 0.72f * (1 - (e - 0.55f) / 0.45f);
        keep *= 1 - v;
    }
    return 1 - keep;
}

void layout(float p, float reach, float rot, Circle *out);

bool buildTables() {
    if (g_map)
        return true;
    static const uint8_t bayer[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
    g_map = static_cast<uint8_t *>(bigAlloc(W * H));
    g_lut = static_cast<uint16_t *>(fastAlloc(LEVELS * 256 * sizeof(uint16_t)));
    g_lev = static_cast<uint8_t *>(fastAlloc(LEV_SIZE));
    g_xc = static_cast<int16_t *>(bigAlloc(H * 2 * N * 4 * sizeof(int16_t)));
    if (!g_map || !g_lut || !g_lev || !g_xc)
        return false;
    for (int y = 0; y < H; y++) {
        for (int x = 0; x < W; x++) {
            const float dither = (bayer[y & 3][x & 3] + 0.5f) / 16.0f;
            const float dx = x + 0.5f - 240, dy = y + 0.5f - 220.8f;
            const float f = clampf(sqrtf(dx * dx + dy * dy) / 278.4f, 0, 1);
            const int g = static_cast<int>(clampf(floorf(f * 15 + dither), 0, 15));
            const int sl = static_cast<int>(clampf(floorf(scrimAt(x + 0.5f, y + 0.5f) * 7 + dither), 0, 7));
            g_map[y * W + x] = static_cast<uint8_t>(g << 4 | sl << 1 | ((x ^ y) & 1));
        }
    }
    for (int lv = 0; lv < LEVELS; lv++) {
        for (int m = 0; m < 256; m++) {
            float rgb[3];
            groundRgb((m >> 4) / 15.0f, rgb);
            const float a = static_cast<float>(lv) / (LEVELS - 1) * (1 - ((m >> 1) & 7) / 7.0f);
            const float cream[3] = {0xF6, 0xE8, 0xD8};
            for (int i = 0; i < 3; i++)
                rgb[i] += (cream[i] - rgb[i]) * a;
            g_lut[lv * 256 + m] = rgb565(rgb, (m & 1) ? 0.25f : -0.25f);
        }
    }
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

void setCirc(Circ &c, const Circle &k, float ringW, bool on) {
    c.cx = k.x;
    c.cy = k.y;
    c.r = k.r;
    c.r2 = k.r * k.r;
    const float ri = k.r - ringW;
    c.ri2 = ri > 0 ? ri * ri : 0;
    c.d = c.r2 - c.ri2;
    c.top = k.y - k.r;
    c.bot = k.y + k.r;
    c.on = on;
}

void buildFrame(const BloomField::State &s, const BloomField::Options &o, float grams, Frame &f) {
    const float p = clampf(grams / (s.target > 0 ? s.target : 1), 0, 1);
    float rot = 0, breath = 0;
    if (!s.reduced) {
        if (o.rotate) {
            const float w = TURN_DEG * PI_F / 180;
            rot = (s.tStop >= 0 && s.t > s.tStop) ? w * (s.tStop + 0.8f * (1 - expf(-(s.t - s.tStop) / 0.8f))) : w * s.t;
        }
        const float amp = BREATH_A * (1 - smoothf(0, 0.05f, p));
        breath = amp * (0.5f - 0.5f * cosf(2 * PI_F * s.t / BREATH_T));
    }
    const float scale = o.rim / R_OPEN;
    const float reach = (R_BUD + (R_OPEN - R_BUD) * powf(p, GROW)) * scale * (1 + breath);
    Circle petals[N], heart[N];
    layout(p, reach, rot, petals);
    layout(HEART_P, R_HEART * scale * (1 + breath), -0.6f * rot + PI_F / N, heart);
    const float heartA = o.heart ? roundf(p * HEART_STEPS) / HEART_STEPS : 0;
    const float ghostA = GHOST_A * ceilf((1 - p) * GHOST_STEPS) / GHOST_STEPS;
    f.p = p;
    f.lambda[C_PETAL] = lambdaOf(FILL_A);
    f.lambda[C_HEART] = lambdaOf(HEART_A * heartA);
    f.lambda[C_PETAL_EDGE] = lambdaOf(EDGE_A);
    f.lambda[C_HEART_EDGE] = lambdaOf(HEART_EDGE_A * heartA);
    f.lambda[C_GHOST_EDGE] = lambdaOf(ghostA);
    for (int i = 0; i < N; i++) {
        setCirc(f.c[i], petals[i], EDGE_W, true);
        setCirc(f.c[N + i], heart[i], EDGE_W, f.lambda[C_HEART] > 0 || f.lambda[C_HEART_EDGE] > 0);
        setCirc(f.c[2 * N + i], g_ghost[i], GHOST_W, f.lambda[C_GHOST_EDGE] > 0);
    }
}

void setWeights(const Frame &f) {
    for (int c = 0; c < NC; c++) {
        int16_t lf, le;
        if (c < N) {
            lf = f.lambda[C_PETAL];
            le = f.lambda[C_PETAL_EDGE];
        } else if (c < 2 * N) {
            lf = f.lambda[C_HEART];
            le = f.lambda[C_HEART_EDGE];
        } else {
            lf = 0;
            le = f.lambda[C_GHOST_EDGE];
        }
        int16_t *w = g_w + c * 4;
        w[0] = static_cast<int16_t>(lf + le);
        w[1] = static_cast<int16_t>(-le);
        w[2] = le;
        w[3] = static_cast<int16_t>(-lf - le);
    }
}

// Crossings of circles [c0, c1) on row y (1/16 px), PARK where the row misses the circle. With a window [xa, xb],
// circles entirely left or right of it are parked too (their crossings would cancel or lie beyond it).
void rowCrossings(const Frame &f, int y, int c0, int c1, int16_t *X, float xa = -1e9f, float xb = 1e9f) {
    const float yc = y + 0.5f;
    for (int c = c0; c < c1; c++) {
        const Circ &C = f.c[c];
        int16_t *x = X + c * 4;
        if (!C.on || yc <= C.top || yc >= C.bot || C.cx + C.r < xa || C.cx - C.r > xb) {
            x[0] = x[1] = x[2] = x[3] = PARK;
            continue;
        }
        const float dy = yc - C.cy, qo = C.r2 - dy * dy;
        float ho = 0, hi = 0;
        if (qo > 0) {
            const float rs = frsqrt(qo);
            ho = qo * rs;
            if (ho > 40) { // inner chord by series: sqrt(ho^2 - d) = ho - d/2ho - d^2/8ho^3 (+ < 0.05 px)
                const float t = C.d * rs;
                hi = ho - 0.5f * t - 0.125f * t * t * rs;
            } else if (qo > C.d) {
                hi = fsqrt(qo - C.d);
            }
        }
        x[0] = fx(C.cx - ho);
        x[1] = fx(C.cx - hi);
        x[2] = fx(C.cx + hi);
        x[3] = fx(C.cx + ho);
    }
}

inline uint32_t keyOf(int x, int slot) { return static_cast<uint32_t>(x + 32768) << 8 | static_cast<uint32_t>(slot); }
inline int keyX(uint32_t k) { return static_cast<int>(k >> 8) - 32768; }

// Refreshes g_key from X (keeping last row's order) and insertion-sorts it; returns the live count.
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

// Fills the pixels of the sorted, disjoint intervals iv on one row, walking the sorted crossing keys [0, n)
// from coverage sum S. dst and map are indexed by field x.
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

// Pixels whose coverage changed on one row between two frames, from the per-slot crossing pairs of the moving
// circles [0, 2N): a 480-bit row mask, read back as runs (gaps under 4 px merged).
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

// Marks the moving circles' changed pixels: per slot the span between the old and new crossing; the whole chord
// when the row enters or leaves a circle; all heart chords when the heart alpha stepped.
bool diffBits(const int16_t *Xo, const int16_t *Xn, bool heartAll, uint32_t *m) {
    bool any = false;
    for (int c = 0; c < 2 * N; c++) {
        const int16_t *o = Xo + c * 4, *v = Xn + c * 4;
        if (heartAll && c >= N) {
            if (o[0] != PARK) {
                setBits(m, o[0] >> 4, o[3] >> 4);
                any = true;
            }
            if (v[0] != PARK) {
                setBits(m, v[0] >> 4, v[3] >> 4);
                any = true;
            }
            continue;
        }
        if (o[0] == v[0] && o[1] == v[1] && o[2] == v[2] && o[3] == v[3])
            continue;
        any = true;
        if (o[0] == PARK || v[0] == PARK) {
            const int16_t *e = o[0] == PARK ? v : o;
            setBits(m, e[0] >> 4, e[3] >> 4);
            continue;
        }
        for (int k = 0; k < 4; k++)
            if (o[k] != v[k])
                setBits(m, (o[k] < v[k] ? o[k] : v[k]) >> 4, (o[k] < v[k] ? v[k] : o[k]) >> 4);
    }
    return any;
}

// The destination rings' own pixels on row y (their alpha stepped; they never move).
bool ghostBits(int y, uint32_t *m) {
    const float yc = y + 0.5f;
    bool any = false;
    for (int i = 0; i < N; i++) {
        const Circle &g = g_ghost[i];
        const float dy = yc - g.y, qo = g.r * g.r - dy * dy;
        if (qo <= 0)
            continue;
        const float ri = g.r - GHOST_W, qi = ri * ri - dy * dy;
        const float ho = fsqrt(qo), hi = qi > 0 ? fsqrt(qi) : 0;
        setBits(m, fx(g.x - ho) >> 4, fx(g.x - hi) >> 4);
        setBits(m, fx(g.x + hi) >> 4, fx(g.x + ho) >> 4);
        any = true;
    }
    return any;
}

// The mask as runs, gaps under 4 px merged.
int maskRuns(const uint32_t *m, Iv *out) {
    int n = 0;
    for (int w = 0; w < MASK_WORDS; w++) {
        uint32_t bits = m[w];
        while (bits) {
            const int s = __builtin_ctz(bits);
            const uint32_t run = ~(bits >> s);
            const int len = run ? __builtin_ctz(run) : 32 - s; // ones from s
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

void windowArc(const BloomField::State &s, float &fill, int &zone) {
    const float te = s.tStop >= 0 ? fminf(s.t, s.tStop) : s.t;
    fill = clampf(te / (s.windowStart > 0 ? s.windowStart : 1), 0, 1);
    zone = te < s.windowStart ? 0 : (te <= s.windowEnd ? 1 : 2);
}

void growBox(lv_area_t &box, const Circ &c) {
    if (!c.on)
        return;
    const float r = sqrtf(c.r2);
    const lv_coord_t x1 = static_cast<lv_coord_t>(floorf(c.cx - r)) - 1, y1 = static_cast<lv_coord_t>(floorf(c.top)) - 1;
    const lv_coord_t x2 = static_cast<lv_coord_t>(ceilf(c.cx + r)) + 1, y2 = static_cast<lv_coord_t>(ceilf(c.bot)) + 1;
    if (box.x2 < box.x1) {
        box = {x1, y1, x2, y2};
        return;
    }
    box.x1 = LV_MIN(box.x1, x1);
    box.y1 = LV_MIN(box.y1, y1);
    box.x2 = LV_MAX(box.x2, x2);
    box.y2 = LV_MAX(box.y2, y2);
}

// Row bands (bandRows tall) covering a ring segment: sampled every half degree on both radii, padded 2 px.
int ringBands(float cx, float cy, float rIn, float rOut, float a0, float a1, int bandRows, lv_area_t *out, int max) {
    int n = 0;
    lv_area_t cur = {0, 0, -1, -1};
    int curBand = -1;
    auto flush = [&] {
        if (cur.x2 >= cur.x1 && n < max)
            out[n++] = {static_cast<lv_coord_t>(cur.x1 - 2), cur.y1, static_cast<lv_coord_t>(cur.x2 + 2), cur.y2};
        cur = {0, 0, -1, -1};
    };
    // walk the segment in angle order; bands are visited in order along the arc, a band may repeat (merged)
    lv_area_t acc[64];
    int nb = 0;
    for (float a = a0; a <= a1 + 0.001f; a += 0.5f) {
        for (float r = rIn; r <= rOut + 0.001f; r += (rOut - rIn) > 0 ? (rOut - rIn) / 2 : 1) {
            const float x = cx + r * cosf(a * PI_F / 180), y = cy + r * sinf(a * PI_F / 180);
            const int band = static_cast<int>(floorf(y)) / bandRows;
            const lv_coord_t px = static_cast<lv_coord_t>(floorf(x)), py0 = static_cast<lv_coord_t>(band * bandRows);
            int k = 0;
            while (k < nb && acc[k].y1 != py0)
                k++;
            if (k == nb) {
                if (nb == 64)
                    continue;
                acc[nb++] = {px, py0, px, static_cast<lv_coord_t>(py0 + bandRows - 1)};
            } else {
                acc[k].x1 = LV_MIN(acc[k].x1, px);
                acc[k].x2 = LV_MAX(acc[k].x2, static_cast<lv_coord_t>(px + 1));
            }
        }
    }
    (void)curBand;
    for (int k = 0; k < nb; k++) {
        cur = acc[k];
        flush();
    }
    return n;
}

bool sameGeometry(const Frame &a, const Frame &b) {
    if (memcmp(a.lambda, b.lambda, sizeof a.lambda) != 0)
        return false;
    for (int c = 0; c < 2 * N; c++)
        if (fabsf(a.c[c].cx - b.c[c].cx) > 0.02f || fabsf(a.c[c].cy - b.c[c].cy) > 0.02f || fabsf(a.c[c].r2 - b.c[c].r2) > 0.5f ||
            a.c[c].on != b.c[c].on)
            return false;
    return true;
}

} // namespace

// ---------------------------------------------------------------- object
lv_obj_t *BloomField::create(lv_obj_t *parent, const Options &options) {
    buildTables();
    opt_ = options;
    g_self = this;
    obj_ = lv_obj_create(parent);
    lv_obj_remove_style_all(obj_);
    lv_obj_set_size(obj_, W, H);
    lv_obj_clear_flag(obj_, static_cast<lv_obj_flag_t>(LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE));
    lv_obj_add_event_cb(obj_, eventCb, LV_EVENT_ALL, this);
    layout(1, opt_.rim, 0, g_ghost);
    g_arcBandCount = ringBands(240, 240, ARC_R - 4, ARC_R + 4, 270 - ARC_HALF - 2, 270 + ARC_HALF + 2, 6, g_arcBands, 16);
    arcDeg_ = -1;
    sprCount_ = 0;
    State s;
    buildFrame(s, opt_, 0, g_cur);
    g_prev = g_cur;
    setWeights(g_cur);
    shown_ = shownV_ = 0;
    primed_ = false;
    box_ = {0, 0, -1, -1};
    protCount_ = 0;
    return obj_;
}

void BloomField::destroy() {
    clearOverlays();
    if (obj_)
        lv_obj_del(obj_);
    obj_ = nullptr;
    if (g_self == this)
        g_self = nullptr;
}

void BloomField::protect(const lv_area_t &area) {
    if (protCount_ < sizeof prot_ / sizeof prot_[0])
        prot_[protCount_++] = area;
}

void BloomField::eventCb(lv_event_t *e) {
    auto *self = static_cast<BloomField *>(lv_event_get_user_data(e));
    const lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_COVER_CHECK) { // every pixel is painted: LVGL skips what lies below
        auto *info = static_cast<lv_cover_check_info_t *>(lv_event_get_param(e));
        if (info->res != LV_COVER_RES_MASKED)
            info->res = LV_COVER_RES_COVER;
    } else if (code == LV_EVENT_DRAW_MAIN) {
        self->draw(lv_event_get_draw_ctx(e));
    }
}

// LVGL path: repaint the clip area with the current frame, then the window arc.
void BloomField::draw(lv_draw_ctx_t *dc) {
    lv_area_t coords, a;
    lv_obj_get_coords(obj_, &coords);
    if (!_lv_area_intersect(&a, dc->clip_area, &coords))
        return;
    const lv_coord_t stride = lv_area_get_width(dc->buf_area);
    auto *buf = reinterpret_cast<uint16_t *>(dc->buf);
    int16_t X[NSLOT];
    const Iv iv = {static_cast<int16_t>(a.x1 - coords.x1), static_cast<int16_t>(a.x2 - coords.x1)};
    const bool narrow = iv.b - iv.a + 1 < NARROW;
    const int a16 = iv.a << 4, b16 = (iv.b + 1) << 4;
    for (lv_coord_t y = a.y1; y <= a.y2; y++) {
        const int ly = y - coords.y1;
        // dst indexed by field x: shift the row pointer so dst[x] lands on the right buffer column
        uint16_t *row = buf + (y - dc->buf_area->y1) * stride - dc->buf_area->x1 + coords.x1;
        if (!narrow) {
            int n;
            BF_PROF(6, rowCrossings(g_cur, ly, 0, NC, X); n = sortSlots(X));
            BF_PROF(7, sweep(g_key, n, LEV_OFF, &iv, 1, row, g_map + ly * W));
            composite(ly, iv.a, iv.b, row);
            continue;
        }
        // narrow area: the coverage at its left edge from the crossings before it, then only the few inside
        uint32_t loc[NSLOT];
        int n = 0, S = LEV_OFF;
        BF_PROF(6, {
            rowCrossings(g_cur, ly, 0, NC, X, static_cast<float>(iv.a), static_cast<float>(iv.b + 1));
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
        });
        BF_PROF(7, sweep(loc, n, S, &iv, 1, row, g_map + ly * W));
        composite(ly, iv.a, iv.b, row);
    }
    if (!opt_.windowArc)
        return;
#ifdef ANITA_FAST_ARCS
    const float cx = coords.x1 + 240.0f, cy = coords.y1 + 240.0f;
    fastArc(dc, cx, cy, ARC_R, 2, 270 - ARC_HALF, 270 + ARC_HALF, CREAM, 56, true);
    if (g_arcFill > 0.01f) {
        const float h = roundf(ARC_HALF * g_arcFill); // whole degrees, as invalidated
        fastArc(dc, cx, cy, ARC_R, 4, 270 - h, 270 + h, g_arcZone == 0 ? CREAM : (g_arcZone == 1 ? SAGE : CORAL), LV_OPA_COVER, true);
    }
#else
    lv_draw_arc_dsc_t arc;
    lv_draw_arc_dsc_init(&arc);
    const lv_point_t c = {static_cast<lv_coord_t>(coords.x1 + 240), static_cast<lv_coord_t>(coords.y1 + 240)};
    arc.rounded = 1;
    arc.color = CREAM;
    arc.opa = 56;
    arc.width = 2;
    lv_draw_arc(dc, &arc, &c, static_cast<uint16_t>(ARC_R + 1), static_cast<uint16_t>(270 - ARC_HALF),
                static_cast<uint16_t>(270 + ARC_HALF));
    if (g_arcFill > 0.01f) {
        const float h = ARC_HALF * g_arcFill;
        arc.opa = LV_OPA_COVER;
        arc.width = 4;
        arc.color = g_arcZone == 0 ? CREAM : (g_arcZone == 1 ? SAGE : CORAL);
        lv_draw_arc(dc, &arc, &c, static_cast<uint16_t>(ARC_R + 2), static_cast<uint16_t>(lroundf(270 - h)),
                    static_cast<uint16_t>(lroundf(270 + h)));
    }
#endif
}

void BloomField::update(const State &s, float dt) {
    const int64_t t0 = nowUs();
    stats_ = Stats();
    // Critically damped follow of the 10 Hz, 0.1 g scale steps: continuous velocity, so motion has no 10 Hz pulse.
    if (!primed_) {
        shown_ = s.grams;
        shownV_ = 0;
    } else {
        const float w = 1.0f / opt_.smoothTau;
        float left = dt;
        while (left > 0) {
            const float h = left > 0.02f ? 0.02f : left;
            shownV_ += (w * w * (s.grams - shown_) - 2 * w * shownV_) * h;
            shown_ += shownV_ * h;
            left -= h;
        }
    }
    float fill;
    int zone;
    windowArc(s, fill, zone);
    const int deg = fill > 0.01f ? static_cast<int>(lroundf(ARC_HALF * fill)) * 4 + zone : -1; // what lv_draw_arc draws
    if (opt_.windowArc && obj_ && deg != arcDeg_) {
        lv_obj_invalidate_area(obj_, &ARC_BOX);
        stats_.invalidated++;
    }
    arcDeg_ = deg;
    g_arcFill = fill;
    g_arcZone = zone;

    Frame next;
    buildFrame(s, opt_, shown_, next);
    if (primed_ && sameGeometry(next, g_cur)) {
        stats_.us = static_cast<uint32_t>(nowUs() - t0);
        return;
    }
    const bool alphaStep = memcmp(next.lambda, g_cur.lambda, sizeof next.lambda) != 0;
    const bool heartAll = next.lambda[C_HEART] != g_cur.lambda[C_HEART] || next.lambda[C_HEART_EDGE] != g_cur.lambda[C_HEART_EDGE];
    const bool ghostAll = next.lambda[C_GHOST_EDGE] != g_cur.lambda[C_GHOST_EDGE];
    const bool full = !primed_ || (alphaStep && !heartAll && !ghostAll); // petal alphas never change
    g_prev = g_cur;
    g_cur = next;
    setWeights(g_cur);
    if (fb_ && obj_) {
        deltaPass(full, heartAll, ghostAll);
    } else if (obj_) {
        if (full || alphaStep) {
            lv_obj_invalidate(obj_);
        } else {
            lv_area_t box = {0, 0, -1, -1};
            for (int c = 0; c < 2 * N; c++)
                growBox(box, g_cur.c[c]);
            lv_area_t u = box;
            if (box_.x2 >= box_.x1)
                _lv_area_join(&u, &box, &box_);
            lv_obj_invalidate_area(obj_, &u);
            box_ = box;
        }
        stats_.full = full;
    }
    primed_ = true;
    stats_.us = static_cast<uint32_t>(nowUs() - t0);
}

// Delta path: rewrite only the pixels whose coverage changed between g_prev and g_cur, straight into the frame
// buffer; pixels under protected areas are left to LVGL (invalidated) so the widgets there are redrawn on top.
void BloomField::deltaPass(bool full, bool heartAll, bool ghostAll) {
    lv_area_t coords;
    lv_obj_get_coords(obj_, &coords);
    int y0 = 0, y1 = H - 1;
    if (!full && !ghostAll) { // only rows a moving circle covers, now or last frame (the ghost rings never move)
        float top = 1e9f, bot = -1e9f;
        for (int c = 0; c < 2 * N; c++) {
            for (const Frame *f : {&g_prev, &g_cur}) {
                if (!f->c[c].on)
                    continue;
                top = fminf(top, f->c[c].top);
                bot = fmaxf(bot, f->c[c].bot);
            }
        }
        if (bot < top)
            return;
        y0 = LV_MAX(0, static_cast<int>(floorf(top)) - 1);
        y1 = LV_MIN(H - 1, static_cast<int>(ceilf(bot)) + 1);
    }
    lv_area_t prot[sizeof protDirty_ / sizeof protDirty_[0]];
    int np = 0;
    for (int i = 0; i < protCount_; i++) {
        prot[np] = prot_[i];
        lv_area_move(&prot[np], -coords.x1, -coords.y1); // to field coordinates
        np++;
    }
    if (opt_.windowArc)
        for (int i = 0; i < g_arcBandCount && np < static_cast<int>(sizeof prot / sizeof prot[0]); i++)
            prot[np++] = g_arcBands[i];
    for (int i = 0; i < np; i++)
        protDirty_[i] = {0, 0, -1, -1};

    int16_t Xo[NSLOT], Xn[NSLOT];
    Iv iv[MAX_IV], wr[MAX_IV + 8];
    const Iv whole = {0, W - 1};
    int touched0 = H, touched1 = -1;
    uint32_t px = 0, rows = 0;
    uint8_t act[sizeof protDirty_ / sizeof protDirty_[0]];
    int na = 0, actUntil = -1; // active protected areas of the current row, valid while y < actUntil
    for (int y = y0; y <= y1; y++) {
        int nIv;
        if (full) {
            iv[0] = whole;
            nIv = 1;
            BF_PROF(0, rowCrossings(g_cur, y, 0, NC, Xn));
            memcpy(g_xc + y * 2 * N * 4, Xn, 2 * N * 4 * sizeof(int16_t));
        } else {
            uint32_t m[MASK_WORDS] = {};
            bool any;
            int16_t *xc = g_xc + y * 2 * N * 4; // last frame's crossings (written below), not recomputed
            BF_PROF(0, {
                memcpy(Xo, xc, 2 * N * 4 * sizeof(int16_t));
                rowCrossings(g_cur, y, 0, 2 * N, Xn);
                if (memcmp(Xo, Xn, 2 * N * 4 * sizeof(int16_t)) != 0)
                    memcpy(xc, Xn, 2 * N * 4 * sizeof(int16_t));
            });
            BF_PROF(1, {
                any = diffBits(Xo, Xn, heartAll, m);
                if (ghostAll)
                    any |= ghostBits(y, m);
                nIv = any ? maskRuns(m, iv) : 0;
            });
            if (nIv == 0)
                continue;
            BF_PROF(0, rowCrossings(g_cur, y, 2 * N, NC, Xn));
        }
        const uint32_t cutC0 = BF_CC();
        if (y >= actUntil) { // the set only changes where an area starts or ends
            na = 0;
            actUntil = H;
            for (int k = 0; k < np; k++) {
                if (y >= prot[k].y1 && y <= prot[k].y2) {
                    act[na++] = static_cast<uint8_t>(k);
                    actUntil = LV_MIN(actUntil, prot[k].y2 + 1);
                } else if (prot[k].y1 > y) {
                    actUntil = LV_MIN(actUntil, static_cast<int>(prot[k].y1));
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
                for (int q = 0; q < na; q++) { // leftmost protected area overlapping [a, b] on this row
                    const int k = act[q];
                    const lv_area_t &P = prot[k];
                    if (P.x2 < a || P.x1 > b)
                        continue;
                    const int pa = LV_MAX(a, P.x1);
                    if (pa < cutA) {
                        cutA = pa;
                        cutB = LV_MIN(b, P.x2);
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
        g_prof[2] += BF_CC() - cutC0;
        if (nWr == 0)
            continue;
        int n;
        BF_PROF(3, n = sortSlots(Xn));
        uint16_t *dst = fb_ + (coords.y1 + y) * W + coords.x1;
        BF_PROF(4, sweep(g_key, n, LEV_OFF, wr, nWr, dst, g_map + y * W));
        if (sprCount_)
            for (int i = 0; i < nWr; i++)
                composite(y, wr[i].a, wr[i].b, dst);
        for (int i = 0; i < nWr; i++)
            px += wr[i].b - wr[i].a + 1;
        rows++;
        touched0 = LV_MIN(touched0, y);
        touched1 = y;
    }
    const uint32_t wbC0 = BF_CC();
#if defined(ESP_PLATFORM)
    if (touched1 >= touched0) // the panel DMA reads PSRAM, not the cache
        Cache_WriteBack_Addr(reinterpret_cast<uint32_t>(fb_ + (coords.y1 + touched0) * W),
                             static_cast<uint32_t>((touched1 - touched0 + 1) * W * 2));
#endif
    for (int i = 0; i < np; i++) {
        if (protDirty_[i].x2 < protDirty_[i].x1)
            continue;
        lv_area_t d = protDirty_[i];
        lv_area_move(&d, coords.x1, coords.y1);
        lv_obj_invalidate_area(obj_, &d);
        stats_.invalidated++;
    }
    g_prof[5] += BF_CC() - wbC0;
    stats_.deltaPx = px;
    stats_.deltaRows = rows;
    stats_.full = full;
}

void BloomField::protectRing(float cx, float cy, float rIn, float rOut, float a0, float a1, int bandRows) {
    lv_area_t bands[64];
    const int n = ringBands(cx, cy, rIn, rOut, a0, a1, bandRows, bands, 64);
    for (int i = 0; i < n; i++)
        protect(bands[i]);
}

// ---------------------------------------------------------------- overlay sprites
namespace {
// Renders obj (and its children) into buf over area, as LVGL's snapshot does, with the real display's draw context.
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

bool BloomField::addOverlay(lv_obj_t *obj) {
    if (sprCount_ >= sizeof spr_ / sizeof spr_[0])
        return false;
    Sprite &s = spr_[sprCount_++];
    s = {obj, {0, 0, -1, -1}, nullptr, nullptr, 0};
    overlayChanged(obj);
    return true;
}

void BloomField::clearOverlays() {
    for (int i = 0; i < sprCount_; i++)
        free(spr_[i].px); // a lives in the same block
    sprCount_ = 0;
}

void BloomField::overlayChanged(lv_obj_t *obj) {
    for (int i = 0; i < sprCount_; i++) {
        Sprite &s = spr_[i];
        if (s.obj != obj)
            continue;
        lv_area_t u;
        renderSprite(s, u);
        if (u.x2 >= u.x1 && obj_) { // repaint the field (and the copy) there
            lv_area_t c;
            lv_obj_get_coords(obj_, &c);
            lv_area_move(&u, c.x1, c.y1);
            lv_obj_invalidate_area(obj_, &u);
        }
        return;
    }
}

// Premultiplied copy. A label without background is rendered once on black (alpha = green / text green);
// anything else twice, on black (= colour x alpha) and on white (alpha from the difference). Returns, in field
// coordinates, the box of pixels that differ from the previous copy (whole areas when the box moved).
bool BloomField::renderSprite(Sprite &s, lv_area_t &changed) {
    changed = {0, 0, -1, -1};
    lv_obj_update_layout(s.obj);
    lv_area_t a;
    lv_obj_get_coords(s.obj, &a);
    const lv_coord_t ext = _lv_obj_get_ext_draw_size(s.obj);
    lv_area_increase(&a, ext, ext);
    lv_area_t fc = {0, 0, W - 1, H - 1};
    if (obj_)
        lv_obj_get_coords(obj_, &fc);
    const lv_area_t old = s.area;
    if (!_lv_area_intersect(&a, &a, &fc)) {
        changed = old;
        s.area = {0, 0, -1, -1};
        return false;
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
    lv_area_move(&a, -fc.x1, -fc.y1);
    const bool same = old.x1 == a.x1 && old.y1 == a.y1 && old.x2 == a.x2 && old.y2 == a.y2 && s.px;
    if (!same && n > s.cap) {
        free(s.px);
        s.px = static_cast<uint16_t *>(bigAlloc(n * 3));
        s.cap = s.px ? n : 0;
        if (!s.px) {
            s.area = {0, 0, -1, -1};
            changed = old;
            return false;
        }
    }
    s.a = reinterpret_cast<uint8_t *>(s.px + s.cap);
    const int w = a.x2 - a.x1 + 1;
    lv_coord_t cx1 = LV_COORD_MAX, cy1 = LV_COORD_MAX, cx2 = -1, cy2 = -1;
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
        al = al < 0 ? 0 : (al > 32 ? 32 : al);
        if (same && s.a[i] == al && (al == 0 || s.px[i] == bk[i]))
            continue;
        if (same) {
            const lv_coord_t x = static_cast<lv_coord_t>(i % w), y = static_cast<lv_coord_t>(i / w);
            cx1 = LV_MIN(cx1, x);
            cx2 = LV_MAX(cx2, x);
            cy1 = LV_MIN(cy1, y);
            cy2 = y;
        }
        s.a[i] = static_cast<uint8_t>(al);
        s.px[i] = bk[i];
    }
    s.area = a;
    if (!same) {
        changed = a;
        if (old.x2 >= old.x1)
            _lv_area_join(&changed, &old, &a);
    } else if (cx2 >= 0) {
        changed = {static_cast<lv_coord_t>(a.x1 + cx1), static_cast<lv_coord_t>(a.y1 + cy1), static_cast<lv_coord_t>(a.x1 + cx2),
                   static_cast<lv_coord_t>(a.y1 + cy2)};
    }
    return true;
}

// out = copy + field x (1 - alpha), on the pixels [x0, x1] of field row y that the field just wrote.
void BloomField::composite(int y, int x0, int x1, uint16_t *dst) const {
    for (int i = 0; i < sprCount_; i++) {
        const Sprite &s = spr_[i];
        if (y < s.area.y1 || y > s.area.y2 || x1 < s.area.x1 || x0 > s.area.x2)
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

uint32_t BloomField::verify(int &worstX, int &worstY) {
    worstX = worstY = -1;
    if (!fb_ || !obj_)
        return 0;
    lv_area_t coords;
    lv_obj_get_coords(obj_, &coords);
    uint16_t ref[W];
    int16_t X[NSLOT];
    const Iv whole = {0, W - 1};
    uint32_t bad = 0;
    for (int y = 0; y < H; y++) {
        rowCrossings(g_cur, y, 0, NC, X);
        const int n = sortSlots(X);
        sweep(g_key, n, LEV_OFF, &whole, 1, ref, g_map + y * W);
        composite(y, 0, W - 1, ref);
        const uint16_t *row = fb_ + (coords.y1 + y) * W + coords.x1;
        for (int x = 0; x < W; x++) {
            if (row[x] == ref[x])
                continue;
            bool skip = false; // LVGL draws on top there
            const lv_point_t pt = {static_cast<lv_coord_t>(x + coords.x1), static_cast<lv_coord_t>(y + coords.y1)};
            for (int k = 0; k < protCount_ && !skip; k++)
                skip = _lv_area_is_point_on(&prot_[k], &pt, 0);
            for (int k = 0; k < g_arcBandCount && !skip && opt_.windowArc; k++)
                skip = x >= g_arcBands[k].x1 && x <= g_arcBands[k].x2 && y >= g_arcBands[k].y1 && y <= g_arcBands[k].y2;
            if (skip)
                continue;
            if (bad++ == 0) {
                worstX = x;
                worstY = y;
            }
        }
    }
    return bad;
}

void BloomField::takeProfile(uint32_t out[PROF_SLOTS]) {
    memcpy(out, g_prof, sizeof g_prof);
    memset(g_prof, 0, sizeof g_prof);
}

} // namespace anita

#endif
