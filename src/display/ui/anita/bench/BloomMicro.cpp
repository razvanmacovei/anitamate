// Bench only: stand-alone timings of the Bloom span renderer's parts on the device (no LVGL in the loop).
#ifdef ANITA_ANIM_BENCH
#include "BenchTypes.h"
#include <lvgl.h>

#include <Arduino.h>
#include <esp_heap_caps.h>
#include <esp_timer.h>
#define BLOOM_NAIVE 0
#define bloom bloom_micro
#include "bloom_impl.h"
#undef bloom
extern "C" int Cache_WriteBack_Addr(uint32_t addr, uint32_t size);

namespace anita::bench {

void bloomMicro(uint16_t *psramFrame) {
    using namespace bloom_micro;
    if (!s_map)
        build_tables();
    State st;
    st.t = 27;
    st.grams = 30;
    geometry(st, s_geo);
    frame_tables();
    lv_color_t *row = static_cast<lv_color_t *>(heap_caps_malloc(480 * 2, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
    uint8_t *mapRow = static_cast<uint8_t *>(heap_caps_malloc(480, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
    auto T = [] { return esp_timer_get_time(); };
    int64_t t;
    volatile uint32_t sink = 0;

    t = T();
    for (int y = 0; y < 480; y++)
        render_row(y, 0, 479, row);
    const int64_t renderSram = T() - t;

    t = T();
    for (int y = 0; y < 480; y++)
        render_row(y, 0, 479, reinterpret_cast<lv_color_t *>(psramFrame) + y * 480);
    const int64_t renderPsram = T() - t;

    Ev *ev[MAX_EV];
    int evTotal = 0;
    t = T();
    for (int y = 0; y < 480; y++)
        evTotal += row_events(y, ev);
    const int64_t events = T() - t;

    const lv_color_t *lut = s_lut + 10 * 256;
    t = T();
    for (int y = 0; y < 480; y++) {
        const uint8_t *m = s_map + y * 480;
        for (int x = 0; x < 480; x++)
            row[x] = lut[m[x]];
    }
    const int64_t fillSram = T() - t;

    t = T();
    for (int y = 0; y < 480; y++) {
        const uint8_t *m = s_map + y * 480;
        lv_color_t *d = reinterpret_cast<lv_color_t *>(psramFrame) + y * 480;
        for (int x = 0; x < 480; x++)
            d[x] = lut[m[x]];
    }
    const int64_t fillPsram = T() - t;

    t = T();
    uint32_t acc = 0;
    for (int y = 0; y < 480; y++) {
        const uint32_t *m = reinterpret_cast<const uint32_t *>(s_map + y * 480);
        for (int x = 0; x < 120; x++)
            acc += m[x];
    }
    sink = acc;
    const int64_t mapRead = T() - t;

    t = T();
    for (int y = 0; y < 480; y++) {
        memcpy(mapRow, s_map + y * 480, 480);
        for (int x = 0; x < 480; x++)
            row[x] = lut[mapRow[x]];
    }
    const int64_t fillMapCopy = T() - t;

    // ground computed per pixel: incremental squared distance and a table, no map
    static uint8_t gtab[2048];
    for (int i = 0; i < 2048; i++) {
        const float d = sqrtf((i + 0.5f) * 256.0f / 4.0f);
        gtab[i] = static_cast<uint8_t>(fminf(240, d / 278.4f * 240.0f + 0.5f));
    }
    static const uint8_t bay[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
    t = T();
    for (int y = 0; y < 480; y++) {
        const float dy = y + 0.5f - 220.8f;
        int32_t D = static_cast<int32_t>(4 * dy * dy) + 479 * 479; // (2x - 479)^2 + 4 dy^2 at x = 0
        int32_t inc = -1912 + 4;                                   // D(x+1) - D(x) = 8x - 1912 + 4
        const uint8_t *b = bay[y & 3];
        for (int x = 0; x < 480; x++) {
            int idx = D >> 8;
            if (idx > 2047)
                idx = 2047;
            const int g = (gtab[idx] + b[x & 3]) >> 4;
            row[x] = lut[(g << 4) | ((x ^ y) & 1)];
            D += inc;
            inc += 8;
        }
    }
    const int64_t fillComputed = T() - t;

    t = T();
    for (int y = 0; y < 480; y++)
        memcpy(psramFrame + y * 480, row, 960);
    Cache_WriteBack_Addr(reinterpret_cast<uint32_t>(psramFrame), 480 * 960);
    const int64_t copyRows = T() - t;

    t = T();
    for (int y = 0; y < 480; y++) {
        uint32_t *d = reinterpret_cast<uint32_t *>(psramFrame + y * 480);
        for (int x = 0; x < 240; x++)
            d[x] = 0x84438443u;
    }
    const int64_t store32 = T() - t;

    Serial.printf("MICRO,renderSram=%.1f,renderPsram=%.1f,events=%.1f(avg %d/row),fillSram=%.1f,fillPsram=%.1f,mapRead=%.1f,"
                  "fillMapCopy=%.1f,fillComputed=%.1f,copyRows=%.1f,store32Psram=%.1f,sink=%u\n",
                  renderSram / 1000.0, renderPsram / 1000.0, events / 1000.0, evTotal / 480, fillSram / 1000.0,
                  fillPsram / 1000.0, mapRead / 1000.0, fillMapCopy / 1000.0, fillComputed / 1000.0, copyRows / 1000.0,
                  store32 / 1000.0, static_cast<unsigned>(sink));
    free(row);
    free(mapRow);
}

} // namespace anita::bench
#endif
