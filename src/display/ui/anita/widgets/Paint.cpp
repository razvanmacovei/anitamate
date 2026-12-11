#include "Paint.h"

#include <initializer_list>
#include <math.h>
#include <stdint.h>

namespace anita {

namespace {

constexpr float PI_F = 3.14159265358979f;

inline float clamp01(float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }
inline float fsqrt(float x) { // x >= 0; libm's sqrtf is a call on this target
    if (x <= 0)
        return 0;
    union {
        float f;
        uint32_t i;
    } u{x};
    u.i = 0x5f3759df - (u.i >> 1);
    float y = u.f;
    y = y * (1.5f - 0.5f * x * y * y);
    y = y * (1.5f - 0.5f * x * y * y);
    return x * y;
}

// Clip box of [x1, x2] x [y1, y2] against the context; false when nothing is left.
bool clipBox(lv_draw_ctx_t *ctx, float x1, float y1, float x2, float y2, lv_area_t &out) {
    const lv_area_t box = {static_cast<lv_coord_t>(floorf(x1)), static_cast<lv_coord_t>(floorf(y1)),
                           static_cast<lv_coord_t>(ceilf(x2)), static_cast<lv_coord_t>(ceilf(y2))};
    return _lv_area_intersect(&out, &box, ctx->clip_area);
}

inline lv_color_t *rowPtr(lv_draw_ctx_t *ctx, lv_coord_t y) {
    const lv_coord_t stride = lv_area_get_width(ctx->buf_area);
    return static_cast<lv_color_t *>(ctx->buf) + (y - ctx->buf_area->y1) * stride - ctx->buf_area->x1;
}

inline void blend(lv_color_t &dst, lv_color_t color, float cov, lv_opa_t opa) {
    if (cov <= 0.002f)
        return;
    const uint32_t a = static_cast<uint32_t>(cov * opa + 0.5f);
    dst = a >= LV_OPA_MAX ? color : lv_color_mix(color, dst, static_cast<lv_opa_t>(a));
}

// Squared distance from p to segment ab.
inline float segDist2(float px, float py, float ax, float ay, float bx, float by) {
    const float dx = bx - ax, dy = by - ay, l2 = dx * dx + dy * dy;
    float t = l2 > 1e-6f ? ((px - ax) * dx + (py - ay) * dy) / l2 : 0;
    t = t < 0 ? 0 : (t > 1 ? 1 : t);
    const float ex = px - (ax + t * dx), ey = py - (ay + t * dy);
    return ex * ex + ey * ey;
}

// ---------------------------------------------------------------- icon geometry (24 grid)
struct Seg {
    float x0, y0, x1, y1;
};
struct Dot {
    float x, y, r;
};
struct Def {
    uint16_t seg0, segN;
    uint8_t dot0, dotN;
    bool playFill; // the play triangle: filled and stroked 2.2 with round joins
};

constexpr int MAX_SEG = 900, MAX_DOT = 16;
Seg g_seg[MAX_SEG];
Dot g_dot[MAX_DOT];
int g_segN = 0, g_dotN = 0;
Def g_def[static_cast<int>(Icon::Count)];
bool g_built = false;

struct Pen {
    float x = 0, y = 0;
    void move(float nx, float ny) {
        x = nx;
        y = ny;
    }
    void line(float nx, float ny) {
        if (g_segN < MAX_SEG)
            g_seg[g_segN++] = {x, y, nx, ny};
        x = nx;
        y = ny;
    }
    void poly(std::initializer_list<float> xy) {
        auto it = xy.begin();
        move(it[0], it[1]);
        for (size_t i = 2; i + 1 < xy.size(); i += 2)
            line(it[i], it[i + 1]);
    }
    // Arc around (cx, cy) from a0 to a1 degrees (y down, clockwise positive); starts with a move unless connected.
    void arc(float cx, float cy, float r, float a0, float a1, bool connect = false) {
        const int n = static_cast<int>(fabsf(a1 - a0) / 7.5f) + 2;
        for (int i = 0; i <= n; i++) {
            const float a = (a0 + (a1 - a0) * i / n) * PI_F / 180;
            const float px = cx + r * cosf(a), py = cy + r * sinf(a);
            if (i == 0 && !connect)
                move(px, py);
            else
                line(px, py);
        }
    }
    void circle(float cx, float cy, float r) { arc(cx, cy, r, 0, 360); }
    void cubic(float c1x, float c1y, float c2x, float c2y, float ex, float ey) {
        const float sx = x, sy = y;
        for (int i = 1; i <= 10; i++) {
            const float t = i / 10.0f, u = 1 - t;
            line(u * u * u * sx + 3 * u * u * t * c1x + 3 * u * t * t * c2x + t * t * t * ex,
                 u * u * u * sy + 3 * u * u * t * c1y + 3 * u * t * t * c2y + t * t * t * ey);
        }
    }
    void roundRect(float rx, float ry, float w, float h, float r) {
        move(rx + r, ry);
        line(rx + w - r, ry);
        arc(rx + w - r, ry + r, r, -90, 0, true);
        line(rx + w, ry + h - r);
        arc(rx + w - r, ry + h - r, r, 0, 90, true);
        line(rx + r, ry + h);
        arc(rx + r, ry + h - r, r, 90, 180, true);
        line(rx, ry + r);
        arc(rx + r, ry + r, r, 180, 270, true);
    }
};

void dot(float x, float y, float r) {
    if (g_dotN < MAX_DOT)
        g_dot[g_dotN++] = {x, y, r};
}

void build() {
    g_built = true;
    for (int i = 0; i < static_cast<int>(Icon::Count); i++) {
        const int s0 = g_segN, d0 = g_dotN;
        Pen p;
        bool play = false;
        switch (static_cast<Icon>(i)) {
        case Icon::Wifi:
            p.arc(12, 19.25f, 13.6f, -133.7f, -46.3f);
            p.arc(12, 19.25f, 9.0f, -133.6f, -46.4f);
            p.arc(12, 19.2f, 4.4f, -137.0f, -43.0f);
            dot(12, 19.3f, 1.2f);
            break;
        case Icon::Bluetooth:
            p.poly({6.5f, 7.5f, 16.5f, 16.5f, 12, 20.5f, 12, 3.5f, 16.5f, 7.5f, 6.5f, 16.5f});
            break;
        case Icon::Slash:
            p.poly({3.5f, 3.5f, 20.5f, 20.5f});
            break;
        case Icon::CupTop:
            p.circle(11, 12, 7.6f);
            p.circle(11, 12, 4.2f);
            p.poly({18.6f, 10.6f, 19.9f, 10.6f});
            p.arc(19.9f, 12, 1.4f, -90, 90, true);
            p.line(18.6f, 13.4f);
            break;
        case Icon::Jug:
            p.poly({5.6f, 8.6f, 16.2f, 8.6f, 15, 11.6f, 16.4f, 19.2f, 16.1f, 20.5f, 15, 20.9f, 8.2f, 20.9f, 7.1f, 20.5f, 6.8f,
                    19.2f, 8.3f, 11.6f, 5.6f, 8.6f});
            p.poly({16.2f, 12.6f, 17.1f, 12.6f});
            p.arc(17.1f, 14.6f, 2, -90, 0, true);
            p.line(19.1f, 16.2f);
            p.arc(17.1f, 16.2f, 2, 0, 90, true);
            p.line(16.5f, 18.2f);
            p.move(10.2f, 2.6f);
            p.cubic(9.2f, 3.8f, 11.2f, 4.5f, 10.2f, 6.0f);
            p.move(13.6f, 2.6f);
            p.cubic(12.6f, 3.8f, 14.6f, 4.5f, 13.6f, 6.0f);
            break;
        case Icon::Water:
            p.move(12, 3.2f);
            p.cubic(15.4f, 7.5f, 17.8f, 10.6f, 17.8f, 13.8f);
            p.arc(12, 13.8f, 5.8f, 0, 180, true);
            p.cubic(6.2f, 10.6f, 8.6f, 7.5f, 12, 3.2f);
            break;
        case Icon::Flush:
            p.move(7.5f, 4.5f);
            p.line(16.5f, 4.5f);
            p.arc(16.5f, 6, 1.5f, -90, 0, true);
            p.line(18, 7.5f);
            p.line(6, 7.5f);
            p.line(6, 6);
            p.arc(7.5f, 6, 1.5f, 180, 270, true);
            p.poly({8.2f, 11, 8.2f, 13.2f});
            p.poly({12, 11, 12, 14.4f});
            p.poly({15.8f, 11, 15.8f, 13.2f});
            p.poly({8.2f, 17, 8.2f, 18.4f});
            p.poly({12, 18.6f, 12, 20});
            p.poly({15.8f, 17, 15.8f, 18.4f});
            break;
        case Icon::Grind:
            p.poly({5.5f, 3.5f, 18.5f, 3.5f, 14.9f, 10, 9.1f, 10, 5.5f, 3.5f});
            p.roundRect(8, 10, 8, 7, 1.2f);
            p.poly({10.5f, 17, 10.5f, 20.5f, 13.5f, 20.5f, 13.5f, 17});
            break;
        case Icon::Info:
            p.circle(12, 12, 9);
            p.poly({12, 11, 12, 16.5f});
            dot(12, 7.7f, 1);
            break;
        case Icon::Power:
            p.poly({12, 3.5f, 12, 11.5f});
            p.arc(12, 12.36f, 7.5f, -50.2f, 230.2f);
            break;
        case Icon::ChevronLeft:
            p.poly({15, 4.5f, 7.5f, 12, 15, 19.5f});
            break;
        case Icon::ChevronRight:
            p.poly({8.25f, 4.5f, 15.75f, 12, 8.25f, 19.5f});
            break;
        case Icon::Minus:
            p.poly({5.5f, 12, 18.5f, 12});
            break;
        case Icon::Plus:
            p.poly({5.5f, 12, 18.5f, 12});
            p.poly({12, 5.5f, 12, 18.5f});
            break;
        case Icon::Check:
            p.poly({5, 12.5f, 9.5f, 17, 19, 7.5f});
            break;
        case Icon::Alert:
            p.circle(12, 12, 9);
            p.poly({12, 7.2f, 12, 13.2f});
            dot(12, 16.6f, 1);
            break;
        case Icon::Play:
            play = true;
            break;
        case Icon::StopLine:
            p.roundRect(7, 7, 10, 10, 1.6f);
            break;
        case Icon::Restart:
            p.arc(11.92f, 12.03f, 7.5f, 4.4f, 313.6f);
            p.poly({17.6f, 3.4f, 17.6f, 6.8f, 14.2f, 6.8f});
            break;
        case Icon::Up:
            p.poly({12, 19.5f, 12, 5});
            p.poly({6.5f, 10.5f, 12, 5, 17.5f, 10.5f});
            break;
        case Icon::Down:
            p.poly({12, 4.5f, 12, 19});
            p.poly({6.5f, 13.5f, 12, 19, 17.5f, 13.5f});
            break;
        case Icon::Close:
            p.poly({6.5f, 6.5f, 17.5f, 17.5f});
            p.poly({17.5f, 6.5f, 6.5f, 17.5f});
            break;
        case Icon::Update:
            p.poly({12, 4, 12, 14.5f});
            p.poly({7.6f, 10.2f, 12, 14.6f, 16.4f, 10.2f});
            p.poly({5.5f, 19.5f, 18.5f, 19.5f});
            break;
        case Icon::Gear: { // 8 teeth (outer 9.5, root 7.2) round a centre ring r 3
            constexpr int T = 8;
            for (int k = 0; k <= T * 4; k++) {
                const int j = k % (T * 4);
                const float tooth = j % 4 == 1 || j % 4 == 2; // two points out, two points in per tooth
                const float a = (j / 4 + (j % 4 == 0 ? -0.18f : j % 4 == 1 ? -0.12f : j % 4 == 2 ? 0.12f : 0.18f)) * 2 * PI_F / T;
                const float r = tooth ? 9.5f : 7.2f;
                const float x = 12 + r * cosf(a), y = 12 + r * sinf(a);
                if (k == 0)
                    p.move(x, y);
                else
                    p.line(x, y);
            }
            p.circle(12, 12, 3);
            break;
        }
        default:
            break;
        }
        g_def[i] = {static_cast<uint16_t>(s0), static_cast<uint16_t>(g_segN - s0), static_cast<uint8_t>(d0),
                    static_cast<uint8_t>(g_dotN - d0), play};
    }
}

// The play triangle M7.8 5.8 v12.4 L18 12 z, filled, with a 2.2 round-joined stroke: inside, or within 1.1 of an edge.
constexpr float TRI[3][2] = {{7.8f, 5.8f}, {7.8f, 18.2f}, {18, 12}};

float triCoverage(float gx, float gy, float k) {
    // inside test (consistent winding)
    bool inside = true;
    for (int i = 0; i < 3; i++) {
        const float *a = TRI[i], *b = TRI[(i + 1) % 3];
        if ((b[0] - a[0]) * (gy - a[1]) - (b[1] - a[1]) * (gx - a[0]) > 0)
            inside = false;
    }
    if (inside)
        return 1;
    float d2 = 1e9f;
    for (int i = 0; i < 3; i++) {
        const float *a = TRI[i], *b = TRI[(i + 1) % 3];
        const float q = segDist2(gx, gy, a[0], a[1], b[0], b[1]);
        d2 = q < d2 ? q : d2;
    }
    return clamp01((1.1f - fsqrt(d2)) * k + 0.5f); // distance in pixels = grid * k
}

} // namespace

void paintIcon(lv_draw_ctx_t *ctx, Icon icon, float cx, float cy, float size, float stroke, lv_color_t color, lv_opa_t opa) {
    if (icon == Icon::None || icon >= Icon::Count || opa == 0)
        return;
    if (!g_built)
        build();
    const Def &d = g_def[static_cast<int>(icon)];
    const float k = size / 24, half = size / 2 + stroke + 1;
    lv_area_t clip;
    if (!clipBox(ctx, cx - half, cy - half, cx + half, cy + half, clip))
        return;
    const float ox = cx - size / 2, oy = cy - size / 2; // grid origin on screen
    const float hw = stroke / 2;
    // segment bounds in pixels, to skip far segments per row
    for (lv_coord_t y = clip.y1; y <= clip.y2; y++) {
        lv_color_t *row = rowPtr(ctx, y);
        const float py = y + 0.5f;
        for (lv_coord_t x = clip.x1; x <= clip.x2; x++) {
            const float px = x + 0.5f;
            float cov = 0;
            if (d.segN) {
                float best = 1e9f;
                for (int i = d.seg0; i < d.seg0 + d.segN; i++) {
                    const Seg &s = g_seg[i];
                    const float q = segDist2(px, py, ox + s.x0 * k, oy + s.y0 * k, ox + s.x1 * k, oy + s.y1 * k);
                    best = q < best ? q : best;
                }
                if (best < (hw + 1) * (hw + 1))
                    cov = clamp01(hw + 0.5f - fsqrt(best));
            }
            for (int i = d.dot0; i < d.dot0 + d.dotN; i++) {
                const Dot &o = g_dot[i];
                const float ex = px - (ox + o.x * k), ey = py - (oy + o.y * k);
                const float c = clamp01(o.r * k + 0.5f - fsqrt(ex * ex + ey * ey));
                cov = c > cov ? c : cov;
            }
            if (d.playFill) {
                const float c = triCoverage((px - ox) / k, (py - oy) / k, k);
                cov = c > cov ? c : cov;
            }
            blend(row[x], color, cov, opa);
        }
    }
}

void paintDisc(lv_draw_ctx_t *ctx, float cx, float cy, float r, lv_color_t color, lv_opa_t opa) {
    lv_area_t clip;
    if (opa == 0 || !clipBox(ctx, cx - r - 1, cy - r - 1, cx + r + 1, cy + r + 1, clip))
        return;
    const float ro2 = (r + 0.5f) * (r + 0.5f), ri2 = r > 0.5f ? (r - 0.5f) * (r - 0.5f) : 0;
    for (lv_coord_t y = clip.y1; y <= clip.y2; y++) {
        lv_color_t *row = rowPtr(ctx, y);
        const float dy = y + 0.5f - cy, dy2 = dy * dy;
        if (dy2 >= ro2)
            continue;
        const float xo = fsqrt(ro2 - dy2);
        const lv_coord_t xa = LV_MAX(clip.x1, static_cast<lv_coord_t>(floorf(cx - xo)));
        const lv_coord_t xb = LV_MIN(clip.x2, static_cast<lv_coord_t>(ceilf(cx + xo)));
        for (lv_coord_t x = xa; x <= xb; x++) {
            const float dx = x + 0.5f - cx, d2 = dx * dx + dy2;
            const float cov = d2 <= ri2 ? 1 : clamp01(r + 0.5f - fsqrt(d2));
            blend(row[x], color, cov, opa);
        }
    }
}

void paintRing(lv_draw_ctx_t *ctx, float cx, float cy, float r, float w, lv_color_t color, lv_opa_t opa) {
    const float ro = r + w / 2, ri = r - w / 2;
    lv_area_t clip;
    if (opa == 0 || !clipBox(ctx, cx - ro - 1, cy - ro - 1, cx + ro + 1, cy + ro + 1, clip))
        return;
    const float ro2 = (ro + 1) * (ro + 1), ri2 = ri > 1 ? (ri - 1) * (ri - 1) : 0;
    for (lv_coord_t y = clip.y1; y <= clip.y2; y++) {
        lv_color_t *row = rowPtr(ctx, y);
        const float dy = y + 0.5f - cy, dy2 = dy * dy;
        if (dy2 >= ro2)
            continue;
        const float xo = fsqrt(ro2 - dy2), xi = dy2 < ri2 ? fsqrt(ri2 - dy2) : 0;
        const float spans[2][2] = {{cx - xo, xi > 0 ? cx - xi : cx + xo}, {cx + xi, cx + xo}};
        for (int s = 0; s < (xi > 0 ? 2 : 1); s++) {
            const lv_coord_t xa = LV_MAX(clip.x1, static_cast<lv_coord_t>(floorf(spans[s][0])));
            const lv_coord_t xb = LV_MIN(clip.x2, static_cast<lv_coord_t>(ceilf(spans[s][1])));
            for (lv_coord_t x = xa; x <= xb; x++) {
                const float dx = x + 0.5f - cx, d = fsqrt(dx * dx + dy2);
                blend(row[x], color, clamp01(fminf(d - ri, ro - d) + 0.5f), opa);
            }
        }
    }
}

void paintLine(lv_draw_ctx_t *ctx, float x0, float y0, float x1, float y1, float w, lv_color_t color, lv_opa_t opa) {
    const float hw = w / 2;
    lv_area_t clip;
    if (opa == 0 || !clipBox(ctx, fminf(x0, x1) - hw - 1, fminf(y0, y1) - hw - 1, fmaxf(x0, x1) + hw + 1, fmaxf(y0, y1) + hw + 1, clip))
        return;
    for (lv_coord_t y = clip.y1; y <= clip.y2; y++) {
        lv_color_t *row = rowPtr(ctx, y);
        for (lv_coord_t x = clip.x1; x <= clip.x2; x++) {
            const float q = segDist2(x + 0.5f, y + 0.5f, x0, y0, x1, y1);
            if (q < (hw + 1) * (hw + 1))
                blend(row[x], color, clamp01(hw + 0.5f - fsqrt(q)), opa);
        }
    }
}

void paintArc(lv_draw_ctx_t *ctx, float cx, float cy, float r, float w, float a0, float a1, lv_color_t color, lv_opa_t opa,
              bool round) {
    if (a1 < a0) {
        const float t = a0;
        a0 = a1;
        a1 = t;
    }
    if (a1 - a0 >= 359.99f) {
        paintRing(ctx, cx, cy, r, w, color, opa);
        return;
    }
    const float ro = r + w / 2, ri = r - w / 2, rc = w / 2, k = PI_F / 180;
    // bounding box of the segment and its caps
    float bx1 = 1e9f, by1 = 1e9f, bx2 = -1e9f, by2 = -1e9f;
    for (float a = a0;; a += 4) {
        const float aa = a < a1 ? a : a1;
        for (const float rr : {ri - 1, ro + 1}) {
            const float x = cx + rr * cosf(aa * k), y = cy + rr * sinf(aa * k);
            bx1 = fminf(bx1, x);
            bx2 = fmaxf(bx2, x);
            by1 = fminf(by1, y);
            by2 = fmaxf(by2, y);
        }
        if (aa >= a1)
            break;
    }
    lv_area_t clip;
    if (opa == 0 || !clipBox(ctx, bx1 - rc - 1, by1 - rc - 1, bx2 + rc + 1, by2 + rc + 1, clip))
        return;
    const float am = (a0 + a1) / 2 * k, half = (a1 - a0) / 2 * k;
    const float mx = cosf(am), my = sinf(am), ch = cosf(half);
    const float c0x = cx + r * cosf(a0 * k), c0y = cy + r * sinf(a0 * k), c1x = cx + r * cosf(a1 * k), c1y = cy + r * sinf(a1 * k);
    const float u0x = cosf(a0 * k), u0y = sinf(a0 * k), u1x = cosf(a1 * k), u1y = sinf(a1 * k);
    for (lv_coord_t y = clip.y1; y <= clip.y2; y++) {
        lv_color_t *row = rowPtr(ctx, y);
        const float py = y + 0.5f - cy;
        for (lv_coord_t x = clip.x1; x <= clip.x2; x++) {
            const float px = x + 0.5f - cx, d = fsqrt(px * px + py * py);
            float cov = 0;
            const float rad = clamp01(fminf(d - ri, ro - d) + 0.5f);
            if (rad > 0 && d > 0) {
                // inside the angular range by the bisector; anti-aliased against the end rays (their outer half only)
                const bool inside = (px * mx + py * my) / d >= ch;
                const float e0 = (px * u0x + py * u0y) > 0 ? fabsf(u0x * py - u0y * px) : 1e9f;
                const float e1 = (px * u1x + py * u1y) > 0 ? fabsf(px * u1y - py * u1x) : 1e9f;
                const float e = fminf(e0, e1);
                cov = rad * (inside ? clamp01(e + 0.5f) : clamp01(0.5f - e));
            }
            if (round && cov < 1) {
                const float e0x = x + 0.5f - c0x, e0y = y + 0.5f - c0y, e1x = x + 0.5f - c1x, e1y = y + 0.5f - c1y;
                cov = fmaxf(cov, clamp01(rc + 0.5f - fsqrt(e0x * e0x + e0y * e0y)));
                cov = fmaxf(cov, clamp01(rc + 0.5f - fsqrt(e1x * e1x + e1y * e1y)));
            }
            blend(row[x], color, cov, opa);
        }
    }
}

void paintRoundRect(lv_draw_ctx_t *ctx, float x, float y, float w, float h, float radius, lv_color_t color, lv_opa_t opa) {
    lv_area_t clip;
    if (opa == 0 || !clipBox(ctx, x - 1, y - 1, x + w + 1, y + h + 1, clip))
        return;
    const float r = fminf(radius, fminf(w, h) / 2);
    const float ix1 = x + r, ix2 = x + w - r, iy1 = y + r, iy2 = y + h - r;
    for (lv_coord_t py = clip.y1; py <= clip.y2; py++) {
        lv_color_t *row = rowPtr(ctx, py);
        const float fy = py + 0.5f;
        const float dy = fy < iy1 ? iy1 - fy : (fy > iy2 ? fy - iy2 : 0);
        for (lv_coord_t px = clip.x1; px <= clip.x2; px++) {
            const float fx = px + 0.5f;
            const float dx = fx < ix1 ? ix1 - fx : (fx > ix2 ? fx - ix2 : 0);
            blend(row[px], color, clamp01(r + 0.5f - fsqrt(dx * dx + dy * dy)), opa);
        }
    }
}

// ---------------------------------------------------------------- icon object
namespace {
struct IconData {
    Icon icon;
    lv_color_t color;
    lv_opa_t opa;
    float stroke;
    lv_coord_t size;
};

void iconEvent(lv_event_t *e) {
    lv_obj_t *obj = lv_event_get_target(e);
    auto *d = static_cast<IconData *>(lv_obj_get_user_data(obj));
    if (lv_event_get_code(e) == LV_EVENT_DELETE) {
        delete d;
        return;
    }
    if (d == nullptr)
        return;
    lv_area_t c;
    lv_obj_get_coords(obj, &c);
    const lv_opa_t o = static_cast<lv_opa_t>(d->opa * lv_obj_get_style_opa_recursive(obj, LV_PART_MAIN) / 255);
    paintIcon(lv_event_get_draw_ctx(e), d->icon, (c.x1 + c.x2 + 1) / 2.0f, (c.y1 + c.y2 + 1) / 2.0f, d->size, d->stroke, d->color, o);
}
} // namespace

lv_obj_t *iconObj(lv_obj_t *parent, Icon icon, lv_coord_t size, lv_color_t color, float stroke, lv_opa_t opa) {
    lv_obj_t *obj = lv_obj_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(obj, size + 4, size + 4);
    lv_obj_set_user_data(obj, new IconData{icon, color, opa, stroke, size});
    lv_obj_add_event_cb(obj, iconEvent, LV_EVENT_DRAW_MAIN, nullptr);
    lv_obj_add_event_cb(obj, iconEvent, LV_EVENT_DELETE, nullptr);
    return obj;
}

void setIcon(lv_obj_t *obj, Icon icon, lv_color_t color, lv_opa_t opa) {
    auto *d = obj ? static_cast<IconData *>(lv_obj_get_user_data(obj)) : nullptr;
    if (d == nullptr || (d->icon == icon && lv_color_to32(d->color) == lv_color_to32(color) && d->opa == opa))
        return;
    d->icon = icon;
    d->color = color;
    d->opa = opa;
    lv_obj_invalidate(obj);
}

void placeIcon(lv_obj_t *obj, lv_coord_t cx, lv_coord_t cy) {
    // the style size: the coords one is 0 until LVGL's next layout pass, which put fresh icons 14 px off centre
    const lv_coord_t x = cx - lv_obj_get_style_width(obj, LV_PART_MAIN) / 2, y = cy - lv_obj_get_style_height(obj, LV_PART_MAIN) / 2;
    if (lv_obj_get_style_x(obj, LV_PART_MAIN) != x || lv_obj_get_style_y(obj, LV_PART_MAIN) != y)
        lv_obj_set_pos(obj, x, y); // only on change: LVGL redraws on every style write
}

} // namespace anita
