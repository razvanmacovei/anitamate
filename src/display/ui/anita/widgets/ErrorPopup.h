// The error popup (round 12): every error the panel can name, in one place. A round sheet (d 380, deep copper, opaque,
// a cream hairline) over the screen dimmed to 55 %, the honey alert at 148, the title (Nunito 22 cream, baseline
// 212) and what to do (Nunito 18 latte, up to 3 centred lines from 232), and an X in a hairline ring at 352 that
// closes it. Errors queue (up to 4, the same title only once); X shows the next. It lives on lv_layer_top(), so it
// stays across screen changes and blocks touches below it.
#pragma once

#include <lvgl.h>

namespace anita {

class ErrorPopup {
  public:
    void create(lv_obj_t *parent = lv_layer_top());
    // Queue an error; shown at once when nothing else is. Returns false when it was already queued or shown.
    bool push(const char *title, const char *message);
    void close(); // the X: drop the shown error, show the next one
    bool visible() const { return count_ > 0; }

  private:
    static constexpr int MAX = 4;
    struct Entry {
        char title[40];
        char message[120];
    };
    void show();
    static void closeCb(lv_event_t *e);

    Entry queue_[MAX] = {};
    int count_ = 0;
    lv_obj_t *backdrop_ = nullptr, *title_ = nullptr, *message_ = nullptr;
};

} // namespace anita
