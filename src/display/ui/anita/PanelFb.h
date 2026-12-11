// LVGL direct mode on the RGB panel's own frame buffer (docs/design/v2/spec.md v3.6): LVGL renders straight into the
// buffer the panel scans out, nothing is copied, and only the cache lines LVGL (or the Bloom's delta path) dirtied
// are written back to PSRAM. Measured on the T-RGB in env:display-anim-bench before it moved here.
#pragma once

#include <stdint.h>

namespace anita::panelfb {

// Switches the default display to direct mode on the panel frame buffer when it can be found (ESP32 RGB panels
// driven through esp_lcd). Returns the frame buffer, or nullptr when the display keeps its own buffers.
uint16_t *enableDirectMode();

// Turns the picture 180 degrees for a screen mounted upside down. With the panel frame buffer, LVGL renders into a
// full-size shadow buffer and the flush copies the rows it touched, reversed, into the panel's buffer; without it,
// LVGL's software rotation does the same on its own buffers. Touch is mirrored by LVGL (driver->rotated) either way.
// Call from the UI task between refreshes. Returns the buffer the Bloom may write into directly: the panel's frame
// buffer when upright, nullptr when rotated (the Bloom then invalidates through LVGL like everything else).
uint16_t *setRotated(bool rotated);

} // namespace anita::panelfb
