#include "PanelFb.h"

#include <lvgl.h>

#if defined(ESP_PLATFORM) && !defined(GAGGIMATE_SIM)
#include <algorithm>
#include <esp_log.h>
#include <soc/soc_memory_layout.h>

extern "C" int Cache_WriteBack_Addr(uint32_t addr, uint32_t size);

namespace anita::panelfb {

namespace {

uint16_t *g_fb = nullptr;
lv_disp_draw_buf_t g_fbBuf;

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

// Nothing to copy: write back the rows LVGL touched in this refresh, so the panel DMA (which reads PSRAM, not the
// cache) sees them.
void directFlush(lv_disp_drv_t *drv, const lv_area_t *, lv_color_t *) {
    if (lv_disp_flush_is_last(drv)) {
        lv_disp_t *disp = _lv_refr_get_disp_refreshing();
        int y1 = drv->ver_res, y2 = -1;
        for (uint16_t i = 0; i < disp->inv_p; i++) {
            if (disp->inv_area_joined[i])
                continue;
            y1 = std::min<int>(y1, disp->inv_areas[i].y1);
            y2 = std::max<int>(y2, disp->inv_areas[i].y2);
        }
        if (y2 >= y1)
            Cache_WriteBack_Addr(reinterpret_cast<uint32_t>(g_fb + y1 * drv->hor_res),
                                 static_cast<uint32_t>((y2 - y1 + 1) * drv->hor_res * 2));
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
    lv_disp_draw_buf_init(&g_fbBuf, g_fb, nullptr, d->driver->hor_res * d->driver->ver_res);
    d->driver->draw_buf = &g_fbBuf;
    d->driver->direct_mode = 1;
    d->driver->flush_cb = directFlush;
    lv_obj_invalidate(lv_scr_act());
    ESP_LOGI("AnitaUI", "direct mode on the panel frame buffer %p", g_fb);
    return g_fb;
}

} // namespace anita::panelfb

#else

namespace anita::panelfb {
uint16_t *enableDirectMode() { return nullptr; }
} // namespace anita::panelfb

#endif
