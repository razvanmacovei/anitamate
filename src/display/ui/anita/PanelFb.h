// LVGL direct mode for the RGB panel (docs/design/v2/spec.md v3.6, v3.12): LVGL draws each refresh into a full-size
// shadow of the panel's frame buffer, out of the panel's sight, and the flush copies the areas it drew onto the
// panel at once (straight, or turned 180 degrees), writing back only those cache lines. Drawing straight into the
// buffer the panel scans out showed half-drawn pictures (bands, broken digits) on every big change. The Bloom's
// delta path still writes single pixels straight into the panel's buffer.
#pragma once

#include <stdint.h>

namespace anita::panelfb {

// Switches the default display to direct mode on the shadow when the panel frame buffer can be found (ESP32 RGB
// panels driven through esp_lcd). Returns the panel frame buffer, or nullptr when the display keeps its own buffers.
uint16_t *enableDirectMode();

// Turns the picture 180 degrees for a screen mounted upside down. With the panel frame buffer, the flush copies the
// areas reversed; without it,
// LVGL's software rotation does the same on its own buffers. Touch is mirrored by LVGL (driver->rotated) either way.
// Call from the UI task between refreshes. Returns the buffer the Bloom may write into directly: the panel's frame
// buffer when upright, nullptr when rotated (the Bloom then invalidates through LVGL like everything else).
uint16_t *setRotated(bool rotated);

} // namespace anita::panelfb
