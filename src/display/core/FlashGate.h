// When flash may be written without the screen showing it.
//
// The panel streams its picture from PSRAM, which shares the bus with the flash. A flash write (settings, the event
// log, a shot file) holds that bus for milliseconds; the panel runs dry and the picture slides sideways for a frame
// (confirmed on the machine: three settings saves on a still menu, three jumps). So writes that can wait, wait until
// the screen is dark: the always-on clock asleep, after ⏻ or the machine's own standby timeout. A save the owner asks
// for in the web app, an error line, an update or a restart still write at once.
#pragma once

#include <atomic>

namespace flashgate {

// True until a screen says otherwise, so a build without a UI (or the boot before the first frame) writes as before.
inline std::atomic<bool> g_dark{true};

inline void setScreenDark(bool dark) { g_dark.store(dark, std::memory_order_relaxed); }
inline bool writeAllowed() { return g_dark.load(std::memory_order_relaxed); }

} // namespace flashgate
