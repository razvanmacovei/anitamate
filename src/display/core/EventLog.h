// The event log: what happened on the machine, kept across restarts so a problem can be looked at later (errors and
// warnings as shown, the controller and scale coming and going, every shot with why it ended, restarts with their
// reason, Wi-Fi losses, low memory).
//
// One line per event, "2026-12-12 08:01:22 ERR popup: Machine not ready" (or "+123s" before the clock is set).
// Lines collect in a PSRAM buffer and go to flash when the screen is dark (core/FlashGate.h: a write makes the picture
// slide), at once for errors, marked lines (shots and who started or stopped them), a restart or a buffer three
// quarters full. Two files rotate:
// /log/ev0.txt takes new lines; past ROTATE_BYTES it becomes /log/ev1.txt (the older one is dropped), so the log
// never holds more than about 2 x ROTATE_BYTES. Served at /api/log/ev1.txt and /api/log/ev0.txt, oldest first.
#pragma once

#include <FS.h>
#include <mutex>
#include <stddef.h>

class EventLog {
  public:
    enum class Level : char { Info = 'I', Warn = 'W', Error = 'E' };
    static constexpr size_t ROTATE_BYTES = 32 * 1024;
    static constexpr size_t BUFFER_BYTES = 16 * 1024; // a few hundred lines: a long morning without standby
    static constexpr unsigned long FLUSH_MS = 5000;

    void begin(fs::FS *fs);
    // From any task. Errors flush on the next loop() rather than here, so a caller never waits on flash.
    void add(Level level, const char *fmt, ...) __attribute__((format(printf, 3, 4)));
    void info(const char *fmt, ...) __attribute__((format(printf, 2, 3)));
    void warn(const char *fmt, ...) __attribute__((format(printf, 2, 3)));
    void error(const char *fmt, ...) __attribute__((format(printf, 2, 3)));
    // An info line that goes to flash at once, like an error: shot start and stop and who asked for them, so a power
    // cut from the back does not take them (owner: a Stop that did not stop, and nothing left to read afterwards).
    void mark(const char *fmt, ...) __attribute__((format(printf, 2, 3)));
    // Writes the buffer out when it is due (or forced). Safe from any task: one write at a time (the plugin loop
    // flushes every few seconds, a requested restart flushes from the web task).
    void loop(bool force = false);

  private:
    void addv(Level level, const char *fmt, va_list ap, bool urgent = false);
    void stamp(char *out, size_t n) const;
    void rotateIfFull();

    fs::FS *fs_ = nullptr;
    std::mutex mutex_;     // the line buffer
    std::mutex fileMutex_; // the files: rotation and append, and the flush buffer below
    char *buf_ = nullptr; // PSRAM
    char *out_ = nullptr; // what one flush writes: PSRAM (not 2 KB on the caller's stack, nor internal RAM)
    size_t len_ = 0;
    size_t dropped_ = 0;
    bool urgent_ = false;
    unsigned long lastFlush_ = 0;
};

extern EventLog eventLog;
