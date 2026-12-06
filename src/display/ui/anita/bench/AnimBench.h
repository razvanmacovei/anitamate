// Temporary on-device benchmark of the three v2 brewing animations (bloom, ripples, orbit), built only by
// env:display-anim-bench (-DANITA_ANIM_BENCH). It replaces the Anita UI's render task: after LVGL is up it shows
// each animation full screen with a v2-style overlay and logs per-frame update + render + flush times over serial
// ("BENCH," / "BUCKET," CSV lines). The rest of the firmware (Wi-Fi, BLE, web) keeps running as usual.
//
//   pio run -e display-anim-bench          (add PLATFORMIO_BUILD_FLAGS=-DANIM_BENCH_FAST for O3 + fast-math renderers)
//   esptool.py --chip esp32s3 -b 921600 write_flash -z 0x10000 .pio/build/display-anim-bench/firmware.bin
//
// Flash only the app at 0x10000 so NVS settings stay. Results start about 10 s after boot; the summary repeats
// every 20 s once all runs are done ("BENCH,DONE").
#pragma once
#ifdef ANITA_ANIM_BENCH

#include <display/drivers/Driver.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

namespace anita::bench {

// Starts the benchmark task on core 1 and returns its handle. LVGL must already be initialised.
TaskHandle_t start(Driver *driver, int brightness);

} // namespace anita::bench

#endif
