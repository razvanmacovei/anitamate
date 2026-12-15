#include "EventLog.h"
#include "FlashGate.h"

#include <Arduino.h>
#include <esp_heap_caps.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

EventLog eventLog;

namespace {
constexpr const char *LOG_DIR = "/log";
constexpr const char *LOG_CUR = "/log/ev0.txt";
constexpr const char *LOG_OLD = "/log/ev1.txt";
constexpr size_t MAX_LINE = 200;
} // namespace

void EventLog::begin(fs::FS *fs) {
    buf_ = static_cast<char *>(heap_caps_malloc(BUFFER_BYTES, MALLOC_CAP_SPIRAM));
    out_ = static_cast<char *>(heap_caps_malloc(BUFFER_BYTES, MALLOC_CAP_SPIRAM));
    if (buf_ == nullptr || out_ == nullptr) { // no log rather than a flush on someone's stack
        heap_caps_free(buf_);
        heap_caps_free(out_);
        buf_ = out_ = nullptr;
        return;
    }
    fs_ = fs;
    if (fs_ && !fs_->exists(LOG_DIR))
        fs_->mkdir(LOG_DIR);
}

void EventLog::stamp(char *out, size_t n) const {
    const time_t now = time(nullptr);
    struct tm t;
    localtime_r(&now, &t);
    if (t.tm_year + 1900 >= 2025)
        strftime(out, n, "%Y-%m-%d %H:%M:%S", &t);
    else // the clock is not set yet (no Wi-Fi time): seconds since boot
        snprintf(out, n, "+%lus", static_cast<unsigned long>(millis() / 1000));
}

void EventLog::addv(Level level, const char *fmt, va_list ap, bool urgent) {
    char line[MAX_LINE];
    char ts[24];
    stamp(ts, sizeof ts);
    const char *tag = level == Level::Error ? "ERR" : level == Level::Warn ? "WRN" : "INF";
    int n = snprintf(line, sizeof line, "%s %s ", ts, tag);
    if (n < 0)
        return;
    int m = vsnprintf(line + n, sizeof line - n - 1, fmt, ap);
    if (m < 0)
        return;
    size_t len = strnlen(line, sizeof line - 2);
    line[len++] = '\n';
    std::lock_guard<std::mutex> lock(mutex_);
    if (buf_ == nullptr)
        return;
    if (len_ + len > BUFFER_BYTES) {
        dropped_++; // flash is behind (a burst): count what did not fit, say so on the next write
        return;
    }
    memcpy(buf_ + len_, line, len);
    len_ += len;
    if (level == Level::Error || urgent)
        urgent_ = true;
}

void EventLog::add(Level level, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    addv(level, fmt, ap);
    va_end(ap);
}

void EventLog::info(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    addv(Level::Info, fmt, ap);
    va_end(ap);
}

void EventLog::mark(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    addv(Level::Info, fmt, ap, true);
    va_end(ap);
}

void EventLog::warn(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    addv(Level::Warn, fmt, ap);
    va_end(ap);
}

void EventLog::error(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    addv(Level::Error, fmt, ap);
    va_end(ap);
}

void EventLog::rotateIfFull() {
    File f = fs_->open(LOG_CUR, "r");
    const size_t size = f ? f.size() : 0;
    if (f)
        f.close();
    if (size < ROTATE_BYTES)
        return;
    if (fs_->exists(LOG_OLD))
        fs_->remove(LOG_OLD);
    fs_->rename(LOG_CUR, LOG_OLD);
}

void EventLog::loop(bool force) {
    if (!fs_)
        return;
    std::lock_guard<std::mutex> file(fileMutex_);
    const unsigned long now = millis();
    size_t n = 0, dropped = 0;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        const bool full = len_ >= BUFFER_BYTES * 3 / 4;
        if (len_ == 0 || (!force && !urgent_ && !full && (!flashgate::writeAllowed() || now - lastFlush_ < FLUSH_MS)))
            return;
        memcpy(out_, buf_, len_);
        n = len_;
        dropped = dropped_;
        len_ = 0;
        dropped_ = 0;
        urgent_ = false;
        lastFlush_ = now;
    }
    rotateIfFull();
    File f = fs_->open(LOG_CUR, "a");
    if (!f)
        return;
    f.write(reinterpret_cast<const uint8_t *>(out_), n);
    if (dropped > 0)
        f.printf("(%u events dropped, the log was busy)\n", static_cast<unsigned>(dropped));
    f.close();
}
