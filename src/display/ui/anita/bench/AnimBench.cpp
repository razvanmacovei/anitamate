// Temporary on-device benchmark of the v2 brewing animations. See AnimBench.h. Only built by
// env:display-anim-bench; env:display excludes this folder.
#ifdef ANITA_ANIM_BENCH
#include "AnimBench.h"

#include "../theme.h"
#include "../widgets/BloomField.h"
#include "../widgets/SideArcs.h"
#include "BenchTypes.h"
#include <Arduino.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <esp_heap_caps.h>
#include <esp_timer.h>
#include <lvgl.h>
#include <soc/soc_memory_layout.h>

extern "C" int Cache_WriteBack_Addr(uint32_t addr, uint32_t size);

namespace anita::bench {

extern BloomField g_field;
volatile uint32_t g_deltaPx = 0;
volatile uint32_t g_fullFrames = 0;

volatile int64_t g_spanUs = 0;
void bloomMicro(uint16_t *psramFrame);

namespace {

constexpr float TARGET = 36, WINDOW_START = 25, WINDOW_END = 32;
constexpr float LOOP_S = 38, DRIP = 6.5f;
constexpr int STRIP_ROWS = 40;
constexpr int MAX_RECORDS = 1024;
constexpr uint32_t START_DELAY_MS = 8000; // let Wi-Fi connect and the serial reader attach

const lv_color_t COPPER = LV_COLOR_MAKE(0x84, 0x43, 0x2A);
const lv_color_t CREAM_V2 = LV_COLOR_MAKE(0xF6, 0xE8, 0xD8);
const lv_color_t SAGE = LV_COLOR_MAKE(0xCD, 0xE3, 0xB2);
const lv_color_t CORAL = LV_COLOR_MAKE(0xFF, 0xC3, 0xB0);
const lv_color_t LATTE = LV_COLOR_MAKE(0xE0, 0xC4, 0xA8);
const lv_color_t ESPRESSO = LV_COLOR_MAKE(0x5A, 0x28, 0x13);

// ---------------------------------------------------------------- the simulated shot (as the bloom demo)
struct Sample {
    float p, f, w;
};
Sample g_sim[static_cast<int>(LOOP_S * 10) + 1];
float g_stop = -1;

float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
float smoothf(float a, float b, float v) {
    const float x = clampf((v - a) / (b - a), 0, 1);
    return x * x * (3 - 2 * x);
}

void simulate(float F, bool keep) {
    float p = 0, f = 0, w = 0, stop = -1;
    for (int i = 0; i <= static_cast<int>(LOOP_S * 100); i++) {
        const float t = i * 0.01f, dt = 0.01f;
        const float pt = stop >= 0 ? 0 : (t < 8 ? 3 : 9);
        p += (pt - p) * (1 - expf(-dt / (stop >= 0 ? 0.35f : 0.8f)));
        const float ft = (stop < 0 && t > DRIP) ? F * powf(fmaxf(0, p) / 9, 0.75f) * smoothf(DRIP, DRIP + 3, t) : 0;
        f += (ft - f) * (1 - expf(-dt / (stop >= 0 ? 0.55f : 0.7f)));
        w += f * dt;
        if (stop < 0 && w + f * 0.55f >= TARGET)
            stop = t;
        if (keep && i % 10 == 0)
            g_sim[i / 10] = {p, f, w};
    }
    g_stop = stop;
}

void calibrate() { // flow constant so the shot reaches 36 g at about 29.3 s
    float lo = 0.5f, hi = 4;
    for (int i = 0; i < 30; i++) {
        const float m = (lo + hi) / 2;
        simulate(m, false);
        if (g_stop < 0 || g_stop > 29.3f)
            lo = m;
        else
            hi = m;
    }
    simulate((lo + hi) / 2, true);
}

Shot shotAt(float t) {
    t = clampf(t, 0, LOOP_S - 0.1f);
    const Sample &v = g_sim[static_cast<int>(t * 10)];
    Shot s{};
    s.t = t;
    s.stopped = g_stop >= 0 && t >= g_stop;
    s.tStop = s.stopped ? g_stop : -1;
    s.tShot = s.stopped ? g_stop : t;
    s.grams = floorf(fmaxf(0, v.w) * 10 + 0.5f) / 10; // the scale reports 0.1 g steps
    s.flow = v.f;
    s.pressure = v.p;
    s.temp = 93 - 1.2f * expf(-((t - 4) * (t - 4)) / 8) + 0.2f * sinf(t * 1.1f);
    s.target = TARGET;
    s.windowStart = WINDOW_START;
    s.windowEnd = WINDOW_END;
    s.phase = s.stopped ? (t < g_stop + 2.5f ? 3 : 4) : (t < 8 ? 0 : (t < 12 ? 1 : 2));
    return s;
}

// ---------------------------------------------------------------- draw profiling
// Draw time per object group, from LV_EVENT_DRAW_MAIN_BEGIN to LV_EVENT_DRAW_MAIN_END (children excluded).
enum Slot { S_FIELD, S_FIELD_EXTRA, S_ARCS, S_PAIR, S_OTHER, S_SPAN, S_COUNT };
int64_t g_slotUs[S_COUNT];
int64_t g_slotT0[S_COUNT];

void slotCb(lv_event_t *e) {
    const int slot = static_cast<int>(reinterpret_cast<intptr_t>(lv_event_get_user_data(e)));
    if (lv_event_get_code(e) == LV_EVENT_DRAW_MAIN_BEGIN)
        g_slotT0[slot] = esp_timer_get_time();
    else
        g_slotUs[slot] += esp_timer_get_time() - g_slotT0[slot];
}

void tag(lv_obj_t *o, Slot slot, bool recursive) {
    lv_obj_add_event_cb(o, slotCb, LV_EVENT_DRAW_MAIN_BEGIN, reinterpret_cast<void *>(static_cast<intptr_t>(slot)));
    lv_obj_add_event_cb(o, slotCb, LV_EVENT_DRAW_MAIN_END, reinterpret_cast<void *>(static_cast<intptr_t>(slot)));
    if (recursive)
        for (uint32_t i = 0; i < lv_obj_get_child_cnt(o); i++)
            tag(lv_obj_get_child(o, i), slot, true);
}

// ---------------------------------------------------------------- v2 overlay: side arcs, phase, pair, Stop
SideArcs g_arcs;
lv_obj_t *g_phase, *g_secs, *g_grams;

lv_obj_t *label(lv_obj_t *parent, const lv_font_t *font, lv_color_t color, const char *text) {
    lv_obj_t *l = lv_label_create(parent);
    lv_obj_set_style_text_font(l, font, 0);
    lv_obj_set_style_text_color(l, color, 0);
    lv_label_set_text(l, text);
    return l;
}

lv_obj_t *rect(lv_obj_t *parent, lv_color_t color, lv_opa_t opa, lv_coord_t radius, lv_coord_t x, lv_coord_t y, lv_coord_t w,
               lv_coord_t h) {
    lv_obj_t *o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_clear_flag(o, static_cast<lv_obj_flag_t>(LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE));
    lv_obj_set_style_bg_color(o, color, 0);
    lv_obj_set_style_bg_opa(o, opa, 0);
    lv_obj_set_style_radius(o, radius, 0);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_size(o, w, h);
    return o;
}

// v3 overlay (docs/design/v2/spec.md v3.1): phase word at the top, the pair "27 s | 31.0 g" (the app's Fraunces 92,
// larger than v3's 64 px: a conservative load), a filled cream Stop circle d 72 at (240, 418), side arcs.
// sprites: the texts and Stop live in a hidden holder and the field composites them (BloomField::addOverlay).
lv_obj_t *g_hold = nullptr;
lv_obj_t *g_gramDigit[5]; // sprite mode: "31.0" as fixed slots, so a 0.1 g step re-renders one glyph
bool g_sprites = false;
lv_obj_t *g_spriteObjs[16];
int g_spriteCount = 0;

void createOverlay(lv_obj_t *scr, bool sprites) {
    const uint32_t first = lv_obj_get_child_cnt(scr);
    g_arcs.create(scr);
    g_arcs.temperature.setMode(SideScale::Mode::Ok);
    g_arcs.pressure.setMode(SideScale::Mode::Ok);
    g_arcs.temperature.setSetpoint(93);
    g_arcs.pressure.setSetpoint(9);
    g_sprites = sprites;
    g_spriteCount = 0;
    lv_obj_t *parent = scr;
    if (sprites) {
        g_hold = lv_obj_create(scr);
        lv_obj_remove_style_all(g_hold);
        lv_obj_set_size(g_hold, 480, 480);
        lv_obj_add_flag(g_hold, LV_OBJ_FLAG_HIDDEN);
        parent = g_hold;
    }
    g_phase = label(parent, theme::FONT_STATE, CREAM_V2, "Preinfusion");
    lv_obj_align(g_phase, LV_ALIGN_TOP_MID, 0, 58);
    g_secs = label(parent, theme::FONT_PAIR, CREAM_V2, "0");
    lv_obj_align(g_secs, LV_ALIGN_TOP_RIGHT, -(480 - 204), 262);
    lv_obj_t *su = label(parent, theme::FONT_STATE, LATTE, "s");
    lv_obj_set_pos(su, 208, 330);
    lv_obj_t *div = rect(parent, CREAM_V2, 90, 0, 232, 284, 2, 64);
    g_grams = label(parent, theme::FONT_PAIR, CREAM_V2, "0.0");
    lv_obj_set_pos(g_grams, 246, 262);
    if (sprites) { // tabular slots: tens, units, point, tenths (the digit width of Fraunces 92 is ~52 px)
        static const lv_coord_t X[4] = {246, 298, 350, 372};
        for (int i = 0; i < 4; i++) {
            g_gramDigit[i] = label(parent, theme::FONT_PAIR, CREAM_V2, "");
            lv_obj_set_pos(g_gramDigit[i], X[i], 262);
        }
        lv_obj_add_flag(g_grams, LV_OBJ_FLAG_HIDDEN);
    }
    lv_obj_t *gu = label(parent, theme::FONT_STATE, LATTE, "g");
    lv_obj_set_pos(gu, 428, 330);
    lv_obj_t *stop = rect(parent, CREAM_V2, LV_OPA_COVER, LV_RADIUS_CIRCLE, 204, 382, 72, 72);
    rect(stop, ESPRESSO, LV_OPA_COVER, 3, 27, 27, 18, 18);
    for (lv_obj_t *o : {g_phase, g_secs, su, div, gu, stop})
        g_spriteObjs[g_spriteCount++] = o;
    if (sprites)
        for (int i = 0; i < 4; i++)
            g_spriteObjs[g_spriteCount++] = g_gramDigit[i];
    for (uint32_t i = first; i < lv_obj_get_child_cnt(scr); i++) {
        lv_obj_t *o = lv_obj_get_child(scr, i);
        tag(o, i < first + 2 ? S_ARCS : ((o == g_secs || o == g_grams) ? S_PAIR : S_OTHER), true);
    }
    if (sprites)
        for (int i = 0; i < g_spriteCount; i++)
            tag(g_spriteObjs[i], (g_spriteObjs[i] == g_secs || g_spriteObjs[i] == g_grams) ? S_PAIR : S_OTHER, true);
}

void setOverlayHidden(lv_obj_t *scr, uint32_t first, bool hidden) {
    for (uint32_t i = first; i < lv_obj_get_child_cnt(scr); i++)
        if (hidden)
            lv_obj_add_flag(lv_obj_get_child(scr, i), LV_OBJ_FLAG_HIDDEN);
}

void overlayChanged(lv_obj_t *o) {
    if (g_sprites)
        g_field.overlayChanged(o);
}

void setText(lv_obj_t *l, const char *txt) { // lv_label_set_text invalidates even for the same string
    if (strcmp(lv_label_get_text(l), txt) != 0) {
        lv_label_set_text(l, txt);
        overlayChanged(l);
    }
}

void updateOverlay(const Shot &s, uint32_t dtMs) {
    g_arcs.temperature.setValue(s.temp);
    g_arcs.pressure.setValue(s.pressure);
    g_arcs.tick(dtMs);
    static const char *const PHASES[5] = {"Preinfusion", "Ramp", "Extraction", "Last drops", "Done"};
    setText(g_phase, PHASES[s.phase]);
    char b[16];
    lv_snprintf(b, sizeof b, "%d", static_cast<int>(s.stopped ? fminf(s.t, g_stop + 1.4f) : s.t));
    setText(g_secs, b);
    const lv_color_t tc = s.tShot < WINDOW_START ? CREAM_V2 : (s.tShot <= WINDOW_END ? SAGE : CORAL);
    if (lv_color_to16(lv_obj_get_style_text_color(g_secs, 0)) != lv_color_to16(tc)) {
        lv_obj_set_style_text_color(g_secs, tc, 0);
        overlayChanged(g_secs);
    }
    lv_snprintf(b, sizeof b, "%d.%d", static_cast<int>(s.grams), static_cast<int>(s.grams * 10 + 0.5f) % 10);
    if (g_sprites) {
        const int g10 = static_cast<int>(s.grams * 10 + 0.5f);
        const char d[4][2] = {{static_cast<char>(g10 >= 100 ? '0' + g10 / 100 : 0), 0},
                              {static_cast<char>('0' + (g10 / 10) % 10), 0}, {'.', 0}, {static_cast<char>('0' + g10 % 10), 0}};
        for (int i = 0; i < 4; i++)
            setText(g_gramDigit[i], d[i]);
    } else {
        setText(g_grams, b);
    }
}

// ---------------------------------------------------------------- measurement hooks
void (*g_origFlush)(lv_disp_drv_t *, const lv_area_t *, lv_color_t *) = nullptr;
void (*g_innerFlush)(lv_disp_drv_t *, const lv_area_t *, lv_color_t *) = nullptr;
volatile int64_t g_flushUs = 0;
volatile uint32_t g_px = 0, g_flushes = 0;

void timedFlush(lv_disp_drv_t *drv, const lv_area_t *area, lv_color_t *px) {
    const int64_t a = esp_timer_get_time();
    g_innerFlush(drv, area, px);
    g_flushUs += esp_timer_get_time() - a;
    g_flushes++;
}

void monitor(lv_disp_drv_t *, uint32_t, uint32_t px) { g_px += px; }

lv_disp_draw_buf_t *g_origBuf = nullptr;
lv_disp_draw_buf_t g_stripBuf;
lv_color_t *g_strip[2] = {nullptr, nullptr};
int g_stripRows = 0;

void installHooks() {
    lv_disp_t *d = lv_disp_get_default();
    g_origFlush = d->driver->flush_cb;
    g_innerFlush = g_origFlush;
    d->driver->flush_cb = timedFlush;
    d->driver->monitor_cb = monitor;
    g_origBuf = d->driver->draw_buf;
}

// The RGB panel's own frame buffer (esp_lcd, IDF 4.4 has no getter): the panel handle is a member of the
// LilyGo_RGBPanel that LVGL's driver user_data points at; the handle's struct holds {fb, fb_size} (offset 72 in
// IDF 4.4.7, found by value so a layout change fails safe).
uint16_t *findPanelFb() {
    const auto *obj = static_cast<const uint8_t *>(lv_disp_get_default()->driver->user_data);
    for (int off = 0; off < 256; off += 4) {
        const uint32_t p = *reinterpret_cast<const uint32_t *>(obj + off);
        if ((p & 3) || !esp_ptr_internal(reinterpret_cast<void *>(p)) || !esp_ptr_internal(reinterpret_cast<void *>(p + 252)))
            continue;
        const auto *w = reinterpret_cast<const uint32_t *>(p);
        for (int i = 0; i < 62; i++)
            if (w[i + 1] == 480u * 480u * 2u && esp_ptr_external_ram(reinterpret_cast<void *>(w[i])))
                return reinterpret_cast<uint16_t *>(w[i]);
    }
    return nullptr;
}

uint16_t *g_fb = nullptr;
lv_disp_draw_buf_t g_fbBuf;

// Direct mode on the panel frame buffer: nothing to copy, only the cache lines LVGL dirtied go to PSRAM.
void directFlush(lv_disp_drv_t *drv, const lv_area_t *, lv_color_t *) {
    if (lv_disp_flush_is_last(drv)) {
        lv_disp_t *disp = _lv_refr_get_disp_refreshing();
        int y1 = 480, y2 = -1;
        for (uint16_t i = 0; i < disp->inv_p; i++) {
            if (disp->inv_area_joined[i])
                continue;
            y1 = std::min<int>(y1, disp->inv_areas[i].y1);
            y2 = std::max<int>(y2, disp->inv_areas[i].y2);
        }
        if (y2 >= y1)
            Cache_WriteBack_Addr(reinterpret_cast<uint32_t>(g_fb + y1 * 480), static_cast<uint32_t>((y2 - y1 + 1) * 960));
    }
    lv_disp_flush_ready(drv);
}

// 0: the app's two full-frame PSRAM buffers. 1: one internal-RAM strip (the flush is synchronous, so a second
// buffer would not overlap anything), as many rows as fit while leaving 16 KB of internal heap for Wi-Fi and BLE.
// 2: direct mode on the panel's frame buffer.
bool useBuffers(int mode) {
    lv_disp_t *d = lv_disp_get_default();
    d->driver->direct_mode = 0;
    g_innerFlush = g_origFlush;
    if (mode == 0) {
        d->driver->draw_buf = g_origBuf;
        return true;
    }
    if (mode == 2) {
        if (!g_fb)
            g_fb = findPanelFb();
        if (!g_fb)
            return false;
        lv_disp_draw_buf_init(&g_fbBuf, g_fb, nullptr, 480 * 480);
        d->driver->draw_buf = &g_fbBuf;
        d->driver->direct_mode = 1;
        g_innerFlush = directFlush;
        return true;
    }
    if (!g_strip[0]) {
        const size_t largest = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL);
        const size_t freeAll = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
        const size_t budget = std::min(largest, freeAll > 16384 ? freeAll - 16384 : 0);
        const int rows = std::min<int>(STRIP_ROWS, static_cast<int>(budget / (480 * sizeof(lv_color_t))));
        if (rows < 8)
            return false;
        g_strip[0] = static_cast<lv_color_t *>(heap_caps_malloc(480 * rows * sizeof(lv_color_t), MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
        if (!g_strip[0])
            return false;
        g_stripRows = rows;
        lv_disp_draw_buf_init(&g_stripBuf, g_strip[0], nullptr, 480 * g_stripRows);
    }
    d->driver->draw_buf = &g_stripBuf;
    return true;
}

// ---------------------------------------------------------------- runs
struct Run {
    const Variant *v;
    const char *label;
    uint16_t periodMs;
    uint8_t fieldDiv; // the field updates on every n-th tick (overlay on every tick)
    uint8_t lite;
    uint8_t buf;
    float t0, t1;
    uint8_t overlay = 1; // 0: overlay hidden, the field alone
    uint8_t delta = 0;   // bloomfield: delta path into the frame buffer (needs buf 2)
    uint8_t rotate = 1;  // bloomfield: 1.2 deg/s turn
    uint8_t rim = 240;   // bloomfield: radius the open bloom reaches (212: inside the side arcs' band)
    uint8_t sprites = 1; // bloomfield delta: texts and Stop composited by the field instead of LVGL
    uint8_t adaptive = 0; // period stretched so the frame's work stays <= 55 % of it (never below 12 fps)
};

constexpr float H0 = 17, H1 = 32; // the 15 s heavy window: opening, full bloom, window, stop

// Round 1 (2026-12-05): full-screen redraws cost 90 to 125 ms per frame (old span renderer, two PSRAM buffers).
// Round 2: optimised BloomField renderer, direct mode on the panel frame buffer (buf 2) and the delta path.
const Run RUNS[] = {
    {&BLOOM_FIELD, "shot-20fps", 50, 1, 0, 2, 0, 36, 1, 1, 1, 212},
    {&BLOOM_FIELD, "shot-20fps-adaptive", 50, 1, 0, 2, 0, 36, 1, 1, 1, 212, 1, 1},
    {&BLOOM_FIELD, "shot-25fps", 40, 1, 0, 2, 0, 36, 1, 1, 1, 212},
    {&BLOOM_FIELD, "shot-15fps", 66, 1, 0, 2, 0, 36, 1, 1, 1, 212},
    {&BLOOM_FIELD, "shot-20fps-lite-adaptive", 50, 1, 1, 2, 0, 36, 1, 1, 1, 212, 1, 1},
};
constexpr int RUN_COUNT = sizeof(RUNS) / sizeof(RUNS[0]);

struct Record {
    float t;
    uint32_t workUs, updUs, flushUs, px;
    uint32_t slotUs[S_COUNT];
    bool fieldTick;
    uint32_t deltaPx;
    bool fullFrame;
};
Record *g_rec = nullptr;

struct Stat {
    int ticks = 0, frames = 0, late = 0;
    float avg = 0, p95 = 0, max = 0, upd = 0, render = 0, flush = 0, px = 0, tickFps = 0, drawFps = 0, cpu = 0;
    float slot[S_COUNT] = {};
    float fieldP95 = 0, otherP95 = 0; // p95 of the ticks that updated the field, and of the others (field-5fps runs)
    float deltaPx = 0;
    int fulls = 0;
};
Stat g_results[RUN_COUNT];
int g_stripRowsUsed[RUN_COUNT];

// Stats over the records with t in [ta, tb). Frame figures count drawn frames only (px > 0).
Stat stats(int n, float ta, float tb, uint16_t periodMs, float elapsedS) {
    Stat s;
    static float ms[MAX_RECORDS];
    double workAll = 0;
    for (int i = 0; i < n; i++) {
        const Record &r = g_rec[i];
        if (r.t < ta || r.t >= tb)
            continue;
        s.ticks++;
        workAll += r.workUs;
        if (r.workUs > periodMs * 1000u)
            s.late++;
        if (r.px == 0 && r.deltaPx == 0)
            continue;
        ms[s.frames++] = r.workUs / 1000.0f;
        s.deltaPx += r.deltaPx;
        s.fulls += r.fullFrame;
        s.upd += r.updUs / 1000.0f;
        s.flush += r.flushUs / 1000.0f;
        s.render += (r.workUs - r.updUs - r.flushUs) / 1000.0f;
        s.px += r.px;
        for (int k = 0; k < S_COUNT; k++)
            s.slot[k] += r.slotUs[k] / 1000.0f;
    }
    if (elapsedS <= 0)
        elapsedS = tb - ta;
    s.tickFps = s.ticks / elapsedS;
    s.drawFps = s.frames / elapsedS;
    s.cpu = static_cast<float>(workAll / 1e4 / elapsedS); // percent of one core
    if (s.frames == 0)
        return s;
    {
        static float fm[MAX_RECORDS], om[MAX_RECORDS];
        int nf = 0, no = 0;
        for (int i = 0; i < n; i++) {
            const Record &r = g_rec[i];
            if (r.t < ta || r.t >= tb || (r.px == 0 && r.deltaPx == 0))
                continue;
            (r.fieldTick ? fm[nf++] : om[no++]) = r.workUs / 1000.0f;
        }
        std::sort(fm, fm + nf);
        std::sort(om, om + no);
        if (nf)
            s.fieldP95 = fm[std::min(nf - 1, static_cast<int>(ceilf(0.95f * nf)) - 1)];
        if (no)
            s.otherP95 = om[std::min(no - 1, static_cast<int>(ceilf(0.95f * no)) - 1)];
    }
    float sum = 0;
    for (int i = 0; i < s.frames; i++)
        sum += ms[i];
    std::sort(ms, ms + s.frames);
    s.avg = sum / s.frames;
    s.p95 = ms[std::min(s.frames - 1, static_cast<int>(ceilf(0.95f * s.frames)) - 1)];
    s.max = ms[s.frames - 1];
    s.upd /= s.frames;
    s.flush /= s.frames;
    s.render /= s.frames;
    s.px /= s.frames;
    s.deltaPx /= s.frames;
    for (int k = 0; k < S_COUNT; k++)
        s.slot[k] /= s.frames;
    return s;
}

void printResult(int i) {
    const Run &r = RUNS[i];
    const Stat &s = g_results[i];
    Serial.printf("BENCH,%d,%s,%s,period=%u,div=%u,lite=%u,buf=%s%d,t=%.0f-%.0f,ticks=%d,frames=%d,avg=%.1f,p95=%.1f,max=%.1f,"
                  "upd=%.1f,render=%.1f,flush=%.1f,px=%.0f,tickfps=%.1f,drawfps=%.1f,late=%d,cpu=%.1f,"
                  "field=%.1f,fieldx=%.1f,arcs=%.1f,pair=%.1f,other=%.1f,span=%.1f,p95field=%.1f,p95rest=%.1f,deltapx=%.0f,fulls=%d\n",
                  i, r.v->name, r.label, r.periodMs, r.fieldDiv, r.lite,
                  r.buf ? "sram" : "psram", r.buf ? g_stripRowsUsed[i] : 480,
                  r.t0, r.t1, s.ticks, s.frames, s.avg, s.p95, s.max, s.upd, s.render, s.flush, s.px, s.tickFps, s.drawFps,
                  s.late, s.cpu, s.slot[S_FIELD], s.slot[S_FIELD_EXTRA], s.slot[S_ARCS], s.slot[S_PAIR], s.slot[S_OTHER],
                  s.slot[S_SPAN], s.fieldP95, s.otherP95, s.deltaPx, s.fulls);
}

// What the delta path must leave to LVGL: the side arcs' ring band (r 205..239, only reached when the bloom opens
// to the rim), and every overlay widget the field does not composite itself.
void protectOverlay(lv_obj_t *scr, uint32_t first) {
    g_field.clearProtected();
    for (uint32_t i = first; i < lv_obj_get_child_cnt(scr); i++) {
        lv_obj_t *o = lv_obj_get_child(scr, i);
        if (o == g_arcs.temperature.obj() || o == g_arcs.pressure.obj() || o == g_hold || lv_obj_has_flag(o, LV_OBJ_FLAG_HIDDEN))
            continue;
        lv_area_t a;
        lv_obj_get_coords(o, &a);
        const lv_coord_t ext = _lv_obj_get_ext_draw_size(o) + 1;
        lv_area_increase(&a, ext, ext);
        g_field.protect(a);
    }
    g_field.protectRing(240, 240, 214, 239, 128, 232, 24); // setpoint index 214..236, track and value 222..230
    g_field.protectRing(240, 240, 214, 239, -52, 52, 24);
    if (g_sprites)
        for (int i = 0; i < g_spriteCount; i++)
            g_field.addOverlay(g_spriteObjs[i]);
}

// The panel frame buffer over serial (base64 rows), for a host-side PNG: tools in the bench notes.
void dumpFb(const char *tag) {
    if (!g_fb)
        return;
    static const char B64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    static char line[1400];
    Serial.printf("FBDUMP,BEGIN,%s,480,480\n", tag);
    for (int y = 0; y < 480; y++) {
        const auto *b = reinterpret_cast<const uint8_t *>(g_fb + y * 480);
        int o = 0;
        for (int i = 0; i < 960; i += 3) {
            const uint32_t v = b[i] << 16 | b[i + 1] << 8 | b[i + 2];
            line[o++] = B64[v >> 18 & 63];
            line[o++] = B64[v >> 12 & 63];
            line[o++] = B64[v >> 6 & 63];
            line[o++] = B64[v & 63];
        }
        line[o] = 0;
        Serial.printf("FB,%d,%s\n", y, line);
        if ((y & 15) == 15)
            vTaskDelay(1);
    }
    Serial.println("FBDUMP,END");
}

const Variant *g_live = nullptr;

void runOne(int idx) {
    const Run &r = RUNS[idx];
    g_stripRowsUsed[idx] = 0;
    if (r.buf && useBuffers(1))
        g_stripRowsUsed[idx] = g_stripRows;
    if (r.buf == 2 && !useBuffers(2))
        Serial.println("BENCH,WARN,no panel frame buffer, direct mode off");
    if (!r.buf)
        useBuffers(0);
    g_fieldConfig.rotate = r.rotate;
    g_fieldConfig.rim = r.rim;

    if (g_live)
        g_live->destroy();
    lv_obj_t *old = lv_scr_act();
    lv_obj_t *scr = lv_obj_create(nullptr);
    lv_obj_set_style_bg_color(scr, COPPER, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(scr, 0, 0);
    lv_obj_set_style_pad_all(scr, 0, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
    const Knobs k{r.lite, false};
    r.v->create(scr, k);
    g_live = r.v;
    const uint32_t fieldObjs = lv_obj_get_child_cnt(scr);
    for (uint32_t i = 0; i < fieldObjs; i++)
        tag(lv_obj_get_child(scr, i), i == 0 ? S_FIELD : S_FIELD_EXTRA, false);
    const bool deltaMode = r.v == &BLOOM_FIELD && r.delta && r.buf == 2;
    createOverlay(scr, deltaMode && r.sprites);
    setOverlayHidden(scr, fieldObjs, !r.overlay);
    lv_scr_load(scr);
    if (old)
        lv_obj_del(old);
    if (r.v == &BLOOM_FIELD && r.delta && lv_disp_get_default()->driver->direct_mode) {
        lv_obj_update_layout(scr);
        g_field.setFrameBuffer(g_fb);
        protectOverlay(scr, fieldObjs);
    }

    // warm-up at t0 (not measured): first update and a full frame
    Shot s = shotAt(r.t0);
    updateOverlay(s, r.periodMs);
    g_arcs.snap();
    r.v->update(s, r.periodMs / 1000.0f);
    lv_obj_invalidate(scr);
    lv_refr_now(nullptr);
    lv_timer_handler();

    {
        uint32_t discard[BloomField::PROF_SLOTS];
        BloomField::takeProfile(discard);
    }
    const float dur = r.t1 - r.t0;
    const int64_t start = esp_timer_get_time();
    int64_t next = start, lastField = start;
    const int64_t period = r.periodMs * 1000LL;
    int n = 0;
    uint32_t tick = 0;
    while (true) {
        const int64_t a = esp_timer_get_time();
        const float el = (a - start) / 1e6f;
        if (el >= dur || n >= MAX_RECORDS)
            break;
        s = shotAt(r.t0 + el);
        g_spanUs = 0;
        g_deltaPx = 0;
        g_fullFrames = 0;
        updateOverlay(s, r.periodMs);
        const bool fieldTick = tick % r.fieldDiv == 0;
        if (fieldTick) {
            r.v->update(s, (a - lastField) / 1e6f);
            lastField = a;
        }
        const int64_t b = esp_timer_get_time();
        g_flushUs = 0;
        g_px = 0;
        memset(g_slotUs, 0, sizeof g_slotUs);
        lv_refr_now(nullptr);
        g_slotUs[S_SPAN] = g_spanUs;
        const int64_t c = esp_timer_get_time();
        Record &rec = g_rec[n++];
        rec = {s.t, static_cast<uint32_t>(c - a), static_cast<uint32_t>(b - a), static_cast<uint32_t>(g_flushUs), g_px, {}, fieldTick,
               g_deltaPx, g_fullFrames > 0};
        for (int k = 0; k < S_COUNT; k++)
            rec.slotUs[k] = static_cast<uint32_t>(g_slotUs[k]);
        tick++;
        lv_timer_handler(); // touch, anims: not part of the frame figure
        static float dumpAt[] = {-1};
        for (float &d : dumpAt)
            if (idx == 0 && d > 0 && s.t >= d) {
                char tag[16];
                lv_snprintf(tag, sizeof tag, "t%d", static_cast<int>(d));
                dumpFb(tag);
                d = -1;
                next = esp_timer_get_time();
            }
        if (r.v == &BLOOM_FIELD && r.delta && tick % 120 == 60) { // correctness: delta frame buffer vs a full render
            int vx, vy;
            const uint32_t bad = g_field.verify(vx, vy);
            Serial.printf("VERIFY,%d,t=%.1f,bad=%u,first=%d:%d\n", idx, s.t, static_cast<unsigned>(bad), vx, vy);
            next = esp_timer_get_time();
        }
        int64_t step = period;
        if (r.adaptive) // keep core 1 at or under ~55 %: a frame that cost w gets w / 0.55 before the next one
            step = std::min<int64_t>(83000, std::max<int64_t>(period, static_cast<int64_t>((c - a) / 0.55)));
        next += step;
        const int64_t now = esp_timer_get_time();
        if (next <= now)
            next = now; // overrun: the next tick starts right away, the rate drops
        else
            vTaskDelay(pdMS_TO_TICKS(std::max<int64_t>(1, (next - now + 500) / 1000)));
    }
    const float elapsed = (esp_timer_get_time() - start) / 1e6f;
    {
        uint32_t prof[BloomField::PROF_SLOTS];
        BloomField::takeProfile(prof);
        if (r.v == &BLOOM_FIELD) // ms per tick
            Serial.printf("PROF,%d,cross=%.2f,iv=%.2f,cut=%.2f,sort=%.2f,fill=%.2f,wb=%.2f,lvCross=%.2f,lvFill=%.2f\n", idx,
                          prof[0] / 240e3f / n, prof[1] / 240e3f / n, prof[2] / 240e3f / n, prof[3] / 240e3f / n,
                          prof[4] / 240e3f / n, prof[5] / 240e3f / n, prof[6] / 240e3f / n, prof[7] / 240e3f / n);
    }
    g_results[idx] = stats(n, -1, 1e9f, r.periodMs, elapsed);
    printResult(idx);
    if (r.t1 - r.t0 > 20) { // full shot: per phase
        static const float EDGES[] = {0, 8, 12, 17, 22, 25, 29.3f, 32, 36};
        for (size_t b = 0; b + 1 < sizeof(EDGES) / sizeof(EDGES[0]); b++) {
            const Stat st = stats(n, EDGES[b], EDGES[b + 1], r.periodMs, 0);
            Serial.printf("BUCKET,%d,%s,t=%.1f-%.1f,ticks=%d,frames=%d,avg=%.1f,p95=%.1f,max=%.1f,upd=%.1f,render=%.1f,"
                          "flush=%.1f,px=%.0f,cpu=%.1f,deltapx=%.0f,field=%.1f,arcs=%.1f,sprites+ovl=%.1f,lvfield=%.1f\n",
                          idx, r.v->name, EDGES[b], EDGES[b + 1], st.ticks, st.frames, st.avg, st.p95, st.max, st.upd,
                          st.render, st.flush, st.px, st.cpu, st.deltaPx, st.slot[S_SPAN], st.slot[S_ARCS],
                          st.upd - st.slot[S_SPAN], st.slot[S_FIELD]);
        }
    }
}

void printHeap(const char *tag) {
    Serial.printf("BENCH,%s,internal_free=%u,internal_largest=%u,psram_free=%u\n", tag,
                  static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_INTERNAL)),
                  static_cast<unsigned>(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL)),
                  static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_SPIRAM)));
}

// Memory bandwidth on this board while Wi-Fi, BLE and the RGB panel DMA run.
void microbench() {
    lv_disp_t *d = lv_disp_get_default();
    uint8_t *fb = reinterpret_cast<uint8_t *>(g_origBuf->buf1);
    uint8_t *fb2 = reinterpret_cast<uint8_t *>(g_origBuf->buf2);
    const size_t n = 480 * 480 * 2;
    uint8_t *in = static_cast<uint8_t *>(heap_caps_malloc(16384, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
    auto rate = [](size_t bytes, int64_t us) { return bytes / static_cast<float>(us); }; // MB/s
    int64_t t = esp_timer_get_time();
    memset(fb, 0x55, n);
    const int64_t setUs = esp_timer_get_time() - t;
    t = esp_timer_get_time();
    memcpy(fb2, fb, n);
    const int64_t cpyUs = esp_timer_get_time() - t;
    t = esp_timer_get_time();
    for (int i = 0; i < 30; i++)
        memset(in, i, 16384);
    const int64_t inUs = esp_timer_get_time() - t;
    // 16-bit stores, one per pixel, as the renderers do
    t = esp_timer_get_time();
    uint16_t *p16 = reinterpret_cast<uint16_t *>(fb);
    for (size_t i = 0; i < n / 2; i++)
        p16[i] = static_cast<uint16_t>(i);
    const int64_t st16Us = esp_timer_get_time() - t;
    t = esp_timer_get_time();
    uint16_t *q16 = reinterpret_cast<uint16_t *>(in);
    for (int k = 0; k < 28; k++)
        for (size_t i = 0; i < 8192; i++)
            q16[i] = static_cast<uint16_t>(i + k);
    const int64_t st16InUs = esp_timer_get_time() - t;
    t = esp_timer_get_time();
    lv_area_t full = {0, 0, 479, 479};
    g_flushUs = 0;
    d->driver->flush_cb(d->driver, &full, reinterpret_cast<lv_color_t *>(fb));
    const int64_t flushUs = esp_timer_get_time() - t;
    Serial.printf("BENCH,MICRO,psram_memset=%.1fMB/s,psram_memcpy=%.1fMB/s,sram_memset=%.1fMB/s,psram_store16=%.1fMB/s,"
                  "sram_store16=%.1fMB/s,flush_full=%.1fms,cpu_mhz=%u\n",
                  rate(n, setUs), rate(n, cpyUs), rate(30 * 16384, inUs), rate(n, st16Us), rate(28 * 16384, st16InUs),
                  flushUs / 1000.0f, static_cast<unsigned>(getCpuFrequencyMhz()));
    free(in);
    lv_obj_invalidate(lv_scr_act());
}

Driver *g_driver = nullptr;
int g_brightness = 16;

void task(void *) {
    g_driver->setBrightness(g_brightness);
    vTaskDelay(pdMS_TO_TICKS(START_DELAY_MS));
    calibrate();
    g_rec = static_cast<Record *>(heap_caps_malloc(sizeof(Record) * MAX_RECORDS, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    installHooks();
    printHeap("START");
    microbench();
#ifdef ANIM_BENCH_MICRO_ONLY
    for (int i = 0; i < 2; i++)
        bloomMicro(reinterpret_cast<uint16_t *>(g_origBuf->buf2));
    for (;;) {
        Serial.println("BENCH,DONE");
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
#endif
#ifdef ANIM_BENCH_FAST
    Serial.printf("BENCH,shot,stop=%.2f,variants=O3-fast-math\n", g_stop);
#else
    Serial.printf("BENCH,shot,stop=%.2f,variants=O2\n", g_stop);
#endif
    for (int i = 0; i < RUN_COUNT; i++)
        runOne(i);
    useBuffers(0);
    printHeap("END");
    for (;;) { // keep the last screen; repeat the summary for late readers
        Serial.println("BENCH,SUMMARY");
        for (int i = 0; i < RUN_COUNT; i++)
            printResult(i);
        Serial.println("BENCH,DONE");
        for (int i = 0; i < 200; i++) {
            lv_timer_handler();
            vTaskDelay(pdMS_TO_TICKS(100));
        }
    }
}

} // namespace

TaskHandle_t start(Driver *driver, int brightness) {
    g_driver = driver;
    g_brightness = brightness;
    TaskHandle_t handle = nullptr;
    xTaskCreatePinnedToCore(task, "AnimBench", 8192, nullptr, 1, &handle, 1);
    return handle;
}

} // namespace anita::bench

#endif
