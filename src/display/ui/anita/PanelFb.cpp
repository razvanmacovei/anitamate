#include "PanelFb.h"

#include <lvgl.h>

#if defined(ESP_PLATFORM) && !defined(GAGGIMATE_SIM)
#include <algorithm>
#include <cstring>
#include <esp_heap_caps.h>
#include <esp_log.h>
#include <soc/soc_memory_layout.h>

extern "C" int Cache_WriteBack_Addr(uint32_t addr, uint32_t size);
extern "C" bool rgbpanel_wait_frame(uint32_t timeoutMs) __attribute__((weak)); // the T-RGB driver

namespace anita::panelfb {

namespace {

uint16_t *g_fb = nullptr;
uint16_t *g_shadow = nullptr; // LVGL renders here; the flush copies what it drew onto g_fb
lv_disp_draw_buf_t g_shadowBuf;

// The RGB panel's frame buffer (esp_lcd in IDF 4.4 has no getter): the panel handle is a member of the panel object
// that LVGL's driver user_data points at; the handle's struct holds {fb, fb_size}. Found by value, so a layout change
// fails safe (nullptr).
uint16_t *findPanelFb(lv_disp_t *disp) {
    const auto *obj = static_cast<const uint8_t *>(disp->driver->user_data);
    if (obj == nullptr)
        return nullptr;
    const uint32_t bytes = static_cast<uint32_t>(disp->driver->hor_res) * disp->driver->ver_res * 2;
    for (int off = 0; off < 256; off += 4) {
        const uint32_t p = *reinterpret_cast<const uint32_t *>(obj + off);
        if ((p & 3) || !esp_ptr_internal(reinterpret_cast<void *>(p)) || !esp_ptr_internal(reinterpret_cast<void *>(p + 252)))
            continue;
        const auto *w = reinterpret_cast<const uint32_t *>(p);
        for (int i = 0; i < 62; i++)
            if (w[i + 1] == bytes && esp_ptr_external_ram(reinterpret_cast<void *>(w[i])))
                return reinterpret_cast<uint16_t *>(w[i]);
    }
    return nullptr;
}

bool g_rotated = false;

constexpr int WRITEBACK_ROWS = 8; // rows copied before they are written back, so the scan never overtakes the copy

void writeBack(int w, int r1, int r2) {
    const uint32_t from = reinterpret_cast<uint32_t>(g_fb + r1 * w) & ~31u; // whole cache lines
    const uint32_t to = reinterpret_cast<uint32_t>(g_fb + (r2 + 1) * w);
    Cache_WriteBack_Addr(from, to - from);
}

// Copy one area LVGL drew in the shadow onto the panel's buffer: straight, or turned 180 degrees (row y lands on
// row H - 1 - y, read right to left). Panel rows are filled top to bottom, the way the panel scans, and written back
// every few rows so the DMA (which reads PSRAM, not the cache) sees them before the scan reaches them.
void present(const lv_area_t &a, int w, int h) {
    const int x1 = std::max<int>(a.x1, 0), x2 = std::min<int>(a.x2, w - 1);
    const int y1 = std::max<int>(a.y1, 0), y2 = std::min<int>(a.y2, h - 1);
    if (x2 < x1 || y2 < y1)
        return;
    const int n = x2 - x1 + 1;
    const int r1 = g_rotated ? h - 1 - y2 : y1, r2 = g_rotated ? h - 1 - y1 : y2; // panel rows, top to bottom
    int done = r1;
    for (int r = r1; r <= r2; r++) {
        if (!g_rotated) {
            memcpy(g_fb + r * w + x1, g_shadow + r * w + x1, n * 2);
        } else {
            const uint16_t *src = g_shadow + (h - 1 - r) * w + x1;
            uint16_t *dst = g_fb + r * w + (w - 1 - x1);
            for (int i = 0; i < n; i++)
                *dst-- = src[i];
        }
        if (r - done + 1 >= WRITEBACK_ROWS || r == r2) {
            writeBack(w, done, r);
            done = r + 1;
        }
    }
}

// LVGL draws a refresh into the shadow, out of the panel's sight; at its end every area it drew is copied onto the
// panel at once. The panel never scans out a half-drawn picture (a screen change, the popup, the woken clock).
void shadowFlush(lv_disp_drv_t *drv, const lv_area_t *, lv_color_t *) {
    if (lv_disp_flush_is_last(drv)) {
        lv_disp_t *disp = _lv_refr_get_disp_refreshing();
        // start right as a frame ends: the copy (a few ms even for the whole screen) then stays ahead of the scan,
        // which takes about 22 ms top to bottom at 12 MHz, so no frame shows half the old picture and half the new
        if (rgbpanel_wait_frame)
            rgbpanel_wait_frame(40);
        for (uint16_t i = 0; i < disp->inv_p; i++)
            if (!disp->inv_area_joined[i])
                present(disp->inv_areas[i], drv->hor_res, drv->ver_res);
    }
    lv_disp_flush_ready(drv);
}

} // namespace

uint16_t *enableDirectMode() {
    lv_disp_t *d = lv_disp_get_default();
    if (d == nullptr || d->driver->direct_mode)
        return nullptr;
    if (!g_fb)
        g_fb = findPanelFb(d);
    if (!g_fb) {
        ESP_LOGW("AnitaUI", "panel frame buffer not found, keeping the LVGL buffers");
        return nullptr;
    }
    const uint32_t px = static_cast<uint32_t>(d->driver->hor_res) * d->driver->ver_res;
    if (d->driver->draw_buf && d->driver->draw_buf->size >= px)
        g_shadow = static_cast<uint16_t *>(d->driver->draw_buf->buf1); // LVGL's own full-size buffer, reused
    else
        g_shadow = static_cast<uint16_t *>(heap_caps_malloc(px * 2, MALLOC_CAP_SPIRAM));
    if (!g_shadow) {
        ESP_LOGW("AnitaUI", "no memory for the shadow buffer, keeping the LVGL buffers");
        return nullptr;
    }
    memcpy(g_shadow, g_fb, px * 2); // what the panel shows now, so the first areas blend onto the same picture
    lv_disp_draw_buf_init(&g_shadowBuf, g_shadow, nullptr, px);
    d->driver->draw_buf = &g_shadowBuf;
    d->driver->direct_mode = 1;
    d->driver->flush_cb = shadowFlush;
    lv_obj_invalidate(lv_scr_act());
    ESP_LOGI("AnitaUI", "direct mode on a shadow of the panel frame buffer %p", g_fb);
    return g_fb;
}

uint16_t *setRotated(bool rotated) {
    lv_disp_t *d = lv_disp_get_default();
    if (d == nullptr)
        return nullptr;
    lv_disp_drv_t *drv = d->driver;
    const lv_disp_rot_t rot = rotated ? LV_DISP_ROT_180 : LV_DISP_ROT_NONE;
    if (!g_fb) { // LVGL's own buffers: its software rotation
        drv->sw_rotate = 1;
        if (drv->rotated != rot)
            lv_disp_set_rotation(d, rot);
        return nullptr;
    }
    g_rotated = rotated;
    drv->sw_rotate = 0; // the flush turns the picture; LVGL only mirrors touch
    drv->rotated = rot;
    lv_obj_invalidate(lv_scr_act());
    ESP_LOGI("AnitaUI", "screen %s", rotated ? "rotated 180" : "upright");
    return rotated ? nullptr : g_fb;
}

} // namespace anita::panelfb

#else

namespace anita::panelfb {
uint16_t *enableDirectMode() { return nullptr; }
uint16_t *setRotated(bool) { return nullptr; } // the simulator stays upright
} // namespace anita::panelfb

#endif
