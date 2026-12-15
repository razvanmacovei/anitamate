#include "Parts.h"

#include <cstring>

namespace anita::parts {

using namespace anita::theme;

namespace {

void clickCb(lv_event_t *e) {
    auto action = reinterpret_cast<Action>(lv_event_get_user_data(e));
    if (action != nullptr)
        action();
}

struct RingData {
    lv_color_t color;
    float opa;
    float r;
};

void ringEvent(lv_event_t *e) {
    lv_obj_t *obj = lv_event_get_target(e);
    auto *d = static_cast<RingData *>(lv_obj_get_user_data(obj));
    if (lv_event_get_code(e) == LV_EVENT_DELETE) {
        delete d;
        return;
    }
    lv_area_t c;
    lv_obj_get_coords(obj, &c);
    paintRing(lv_event_get_draw_ctx(e), (c.x1 + c.x2 + 1) / 2.0f, (c.y1 + c.y2 + 1) / 2.0f, d->r, 1.5f, d->color, opa(d->opa));
}

} // namespace

lv_obj_t *hit(lv_obj_t *parent, lv_coord_t x, lv_coord_t y, lv_coord_t w, lv_coord_t h, Action action, lv_coord_t radius,
              lv_coord_t extHit) {
    lv_obj_t *o = box(parent);
    lv_obj_add_flag(o, LV_OBJ_FLAG_CLICKABLE);
    setPos(o, x, y);
    setSize(o, w, h);
    if (radius >= 0 || radius == LV_RADIUS_CIRCLE) {
        lv_obj_set_style_radius(o, radius, LV_PART_MAIN);
        lv_obj_set_style_bg_color(o, CREAM, LV_PART_MAIN | LV_STATE_PRESSED);
        lv_obj_set_style_bg_opa(o, opa(0.14f), LV_PART_MAIN | LV_STATE_PRESSED);
    }
    if (extHit > 0)
        lv_obj_set_ext_click_area(o, extHit);
    markHitArea(o);
    lv_obj_add_event_cb(o, clickCb, LV_EVENT_CLICKED, reinterpret_cast<void *>(action));
    return o;
}

void setAction(lv_obj_t *hitObj, Action action) {
    lv_obj_remove_event_cb(hitObj, clickCb);
    lv_obj_add_event_cb(hitObj, clickCb, LV_EVENT_CLICKED, reinterpret_cast<void *>(action));
}

lv_obj_t *dot(lv_obj_t *parent, lv_coord_t d, lv_color_t color) {
    lv_obj_t *o = box(parent);
    setSize(o, d, d);
    lv_obj_set_style_radius(o, LV_RADIUS_CIRCLE, LV_PART_MAIN);
    lv_obj_set_style_bg_color(o, color, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, LV_PART_MAIN);
    return o;
}

// ---------------------------------------------------------------- Row
lv_obj_t *Row::text(lv_obj_t *parent, const lv_font_t *font, lv_color_t color, float gapBefore) {
    lv_obj_t *o = label(parent, font, color);
    obj_[n_] = o;
    kind_[n_] = TEXT;
    gap_[n_] = gapBefore;
    n_++;
    return o;
}

lv_obj_t *Row::icon(lv_obj_t *parent, Icon ic, lv_coord_t size, lv_color_t color, float w, float dy, float gapBefore,
                    float stroke) {
    lv_obj_t *o = iconObj(parent, ic, size, color, stroke);
    obj_[n_] = o;
    kind_[n_] = ICON;
    w_[n_] = w;
    dy_[n_] = dy;
    gap_[n_] = gapBefore;
    n_++;
    return o;
}

lv_obj_t *Row::dotItem(lv_obj_t *parent, lv_coord_t d, lv_color_t color, float dy, float gapBefore) {
    lv_obj_t *o = dot(parent, d, color);
    obj_[n_] = o;
    kind_[n_] = DOT;
    w_[n_] = d;
    dy_[n_] = dy;
    gap_[n_] = gapBefore;
    n_++;
    return o;
}

float Row::width() const {
    float W = 0;
    bool first = true;
    for (int i = 0; i < n_; i++) {
        if (lv_obj_has_flag(obj_[i], LV_OBJ_FLAG_HIDDEN))
            continue;
        const float w = kind_[i] == TEXT ? textWidth(lv_obj_get_style_text_font(obj_[i], LV_PART_MAIN), lv_label_get_text(obj_[i]))
                                         : w_[i];
        W += w + (first ? 0 : gap_[i]);
        first = false;
    }
    return W;
}

void Row::layout(lv_coord_t cx, lv_coord_t baseline) {
    float x = cx - width() / 2;
    bool first = true;
    for (int i = 0; i < n_; i++) {
        lv_obj_t *o = obj_[i];
        if (lv_obj_has_flag(o, LV_OBJ_FLAG_HIDDEN))
            continue;
        if (!first)
            x += gap_[i];
        first = false;
        if (kind_[i] == TEXT) {
            const lv_font_t *f = lv_obj_get_style_text_font(o, LV_PART_MAIN);
            setPos(o, static_cast<lv_coord_t>(lroundf(x)), baseline - ascent(f));
            x += textWidth(f, lv_label_get_text(o));
        } else {
            // the style size, not the coords: a glyph made this render has no coords yet, so it would land 9 px off
            // and jump into place a frame later (the arrow in "86° ↓ 80°")
            const lv_coord_t w = lv_obj_get_style_width(o, LV_PART_MAIN), h = lv_obj_get_style_height(o, LV_PART_MAIN);
            setPos(o, static_cast<lv_coord_t>(lroundf(x + w_[i] / 2 - w / 2.0f)),
                           static_cast<lv_coord_t>(lroundf(baseline - dy_[i] - h / 2.0f)));
            x += w_[i];
        }
    }
}

void Row::setVisible(bool visible) {
    for (int i = 0; i < n_; i++)
        theme::setVisible(obj_[i], visible);
}

// ---------------------------------------------------------------- StatusRow
namespace {
constexpr lv_coord_t STATUS_S = 17, STATUS_PITCH = 35;
} // namespace

void StatusRow::create(lv_obj_t *parent, bool inPlace) {
    inPlace_ = inPlace;
    const Action acts[3] = {actions::wifiTap, actions::scaleTap, actions::updateTap};
    const Icon icons[3] = {Icon::Wifi, Icon::Bluetooth, Icon::Update};
    for (int i = 0; i < 3; i++) {
        Item &it = items_[i];
        it.hit = hit(parent, 0, STATUS_Y - 15, 30, 30, acts[i], LV_RADIUS_CIRCLE, 2);
        it.glyph = iconObj(parent, icons[i], STATUS_S, CREAM, 1.5f);
        it.slash = iconObj(parent, Icon::Slash, STATUS_S, LATTE, 1.5f);
        it.state = -1;
    }
}

void StatusRow::style(Item &it, Icon icon, int state, float pulse) {
    const float k = k_;
    switch (state) {
    case 0: // fine (only the scale shows so): cream, clear enough to read at a glance
        setIcon(it.glyph, icon, CREAM, opa(0.75f * k));
        break;
    case 1:
        setIcon(it.glyph, icon, HONEY, opa(pulse * k));
        break;
    case 3:
        setIcon(it.glyph, icon, HONEY, opa(0.78f * k));
        break;
    default: // off: an alert, struck through in honey
        setIcon(it.glyph, icon, HONEY, opa(0.78f * k));
        break;
    }
    setIcon(it.slash, Icon::Slash, HONEY, opa(0.78f * k));
    theme::setVisible(it.slash, state == 2 && k > 0.01f);
    theme::setVisible(it.glyph, k > 0.01f);
    theme::setVisible(it.hit, k > 0.5f);
}

void StatusRow::update(const ViewModel &vm, float around) {
    const SystemVM &s = vm.system;
    const int wifi = s.apActive ? 3 : s.wifi ? 0 : vm.local.wifiSearching ? 1 : 2;
    const int scale = s.scaleConnected ? 0 : vm.local.scaleSearching ? 1 : 2;
    // Only what needs attention: a link that is down, searching or in setup, and an update that waits.
    // The scale always shows: it decides whether a shot stops on the cup's weight or on the pump's estimate.
    const int states[3] = {wifi, scale, s.updateAvailable ? 3 : 0};
    const auto shownAt = [&](int i) { return states[i] != 0 || i == 1; };
    int n = 0;
    for (int i = 0; i < 3; i++)
        if (shownAt(i))
            n++;
    const lv_coord_t x0 = CENTER - (n - 1) * STATUS_PITCH / 2;
    int slot = 0;
    for (int i = 0; i < 3; i++) {
        Item &it = items_[i];
        const bool shown = shownAt(i);
        theme::setVisible(it.hit, shown);
        theme::setVisible(it.glyph, shown);
        if (!shown) {
            theme::setVisible(it.slash, false);
            it.state = -1;
            continue;
        }
        // in a row, or beside the temperature: first left, then right, outwards
        const int k = slot++;
        const lv_coord_t x = around > 0 ? static_cast<lv_coord_t>(lroundf(CENTER + (k % 2 ? 1 : -1) * (around / 2 + 22 + (k / 2) * STATUS_PITCH)))
                                        : x0 + k * STATUS_PITCH;
        setPos(it.hit, x - 15, STATUS_Y - 15);
        placeIcon(it.glyph, x, STATUS_Y);
        placeIcon(it.slash, x, STATUS_Y);
        it.state = states[i];
    }
    tick(vm, lv_tick_get());
}

void StatusRow::tick(const ViewModel &, uint32_t nowMs) {
    const float pulse = 0.3f + 0.5f * (0.5f + 0.5f * cosf(nowMs / 1000.0f * 2 * 3.14159265f / 1.6f));
    const Icon icons[3] = {Icon::Wifi, Icon::Bluetooth, Icon::Update};
    for (int i = 0; i < 3; i++)
        if (items_[i].state >= 0)
            style(items_[i], icons[i], items_[i].state, pulse);
}

void StatusRow::setOpa(float k) { k_ = k; }

// ---------------------------------------------------------------- TopLine
void TopLine::create(lv_obj_t *parent, lv_coord_t baseline) {
    y_ = baseline;
    msgL_ = msg_.text(parent, FONT_N18, LATTE);
    warn_.icon(parent, Icon::Alert, 18, HONEY, 18, 6, 0, 1.6f);
    warnL_ = warn_.text(parent, FONT_N18, HONEY, 8);
    warnHit_ = hit(parent, 0, baseline - 30, 10, 44, actions::nextWarning, 20);
    lastDot_ = last_.dotItem(parent, 6, LATTE, 6);
    lastL_ = last_.text(parent, FONT_N18, LATTE, 6);
    msg_.setVisible(false);
    warn_.setVisible(false);
    last_.setVisible(false);
    theme::setVisible(warnHit_, false);
}

namespace {
const char *firstWarning(const WarningsVM &w, bool flush) {
    if (w.active(Warning::Water))
        return "Water low";
    if (w.active(Warning::ScaleBattery))
        return "Scale battery low";
    if (w.active(Warning::Clean))
        return "Time to clean";
    if (flush && w.active(Warning::Flush))
        return "Flush first";
    if (w.active(Warning::Switch))
        return "Check the switch";
    return nullptr;
}
} // namespace

void TopLine::update(const ViewModel &vm, bool lastShot, bool warnings, bool flush) {
    const char *warning = warnings ? firstWarning(vm.warnings, flush) : nullptr;
    const bool m = vm.local.message[0] != '\0';
    const bool w = !m && warning != nullptr;
    const bool l = !m && !w && lastShot && vm.local.lastValid;
    showing_ = m || w || l;
    msg_.setVisible(m);
    warn_.setVisible(w);
    last_.setVisible(l);
    theme::setVisible(warnHit_, w);
    if (m) {
        setText(msgL_, vm.local.message);
        msg_.layout(CENTER, y_);
    }
    if (w) {
        setText(warnL_, warning);
        warn_.layout(CENTER, y_);
        const lv_coord_t W = static_cast<lv_coord_t>(warn_.width());
        setPos(warnHit_, CENTER - W / 2 - 20, y_ - 30);
        setSize(warnHit_, W + 40, 44);
    }
    if (l) {
        char buf[32];
        snprintf(buf, sizeof buf, "%d s   %.1f g", static_cast<int>(vm.local.lastTimeS), static_cast<double>(vm.local.lastWeight));
        setText(lastL_, buf);
        const lv_color_t zc[3] = {LATTE, SAGE, CORAL};
        setBg(lastDot_, zc[vm.local.lastZone > 2 ? 1 : vm.local.lastZone], opa(0.8f));
        setOpa(lastL_, opa(0.8f));
        last_.layout(CENTER, y_);
    }
}

// ---------------------------------------------------------------- TargetLine, ReadyWord, RiseLine
void TargetLine::create(lv_obj_t *parent, lv_coord_t baseline) {
    y_ = baseline;
    arrow_ = row_.icon(parent, Icon::Up, 20, HONEY, 14, 7, 0, 1.7f);
    label_ = row_.text(parent, FONT_N20, LATTE, 6);
}

void TargetLine::update(float target, bool up) {
    char buf[16];
    snprintf(buf, sizeof buf, "%d\xC2\xB0", static_cast<int>(lroundf(target)));
    setText(label_, buf);
    setIcon(arrow_, up ? Icon::Up : Icon::Down, HONEY);
    row_.layout(CENTER, y_);
}

void TargetLine::setOpa(lv_opa_t o) {
    theme::setOpa(label_, o);
    theme::setOpa(arrow_, o);
}

void ReadyWord::create(lv_obj_t *parent, const lv_font_t *font, lv_coord_t baseline) {
    y_ = baseline;
    const float size = font->line_height > 26 ? 20 : 18;
    dot_ = row_.dotItem(parent, 7, SAGE, size * 0.33f);
    label_ = row_.text(parent, font, CREAM, 7);
}

void ReadyWord::update(const char *text) {
    setText(label_, text);
    row_.layout(CENTER, y_);
}

void ReadyWord::setOpa(lv_opa_t o) {
    theme::setOpa(label_, o);
    setBg(dot_, SAGE, o);
}

void RiseLine::create(lv_obj_t *parent, const lv_font_t *font, lv_coord_t baseline) {
    y_ = baseline;
    size_ = font == FONT_N16 ? 16 : 18;
    a_ = row_.text(parent, font, LATTE);
    arrow_ = row_.icon(parent, Icon::Up, size_, HONEY, size_, size_ / 3.0f, 8, 1.7f);
    b_ = row_.text(parent, font, CREAM, 6);
}

void RiseLine::update(float now, float target, bool up) {
    char buf[16];
    snprintf(buf, sizeof buf, "%d\xC2\xB0", static_cast<int>(lroundf(now)));
    setText(a_, buf);
    snprintf(buf, sizeof buf, "%d\xC2\xB0", static_cast<int>(lroundf(target)));
    setText(b_, buf);
    setIcon(arrow_, up ? Icon::Up : Icon::Down, HONEY);
    row_.layout(CENTER, y_);
}

// ---------------------------------------------------------------- TempTop
namespace {
constexpr lv_coord_t TEMP_TOP_Y = STATUS_Y + 6;
} // namespace

void TempTop::create(lv_obj_t *parent, Kind kind) {
    kind_ = kind;
    rise_.create(parent, FONT_N18, TEMP_TOP_Y);
    ready_.create(parent, FONT_N18, TEMP_TOP_Y);
    liveL_ = live_.text(parent, FONT_N18, LATTE);
    liveArrow_ = live_.icon(parent, Icon::Up, 18, HONEY, 18, 6, 6, 1.7f);
    rise_.setVisible(false);
    ready_.setVisible(false);
    live_.setVisible(false);
}

float TempTop::update(const ViewModel &vm) {
    char buf[16];
    snprintf(buf, sizeof buf, "%d\xC2\xB0", static_cast<int>(lroundf(vm.boiler.currentTemp)));
    const bool on = heaterOn(vm), ready = readyNow(vm);
    // which form: 0 the bare value, 1 the value with an arrow, 2 the ready word, 3 the rise line
    int form;
    lv_color_t col = LATTE;
    if (kind_ == Kind::Shot) {
        form = !vm.brew.active && warming(vm) ? 3 : 0;
        col = CREAM;
    } else if (!on) {
        form = 0;
    } else if (ready) {
        form = 2;
    } else {
        form = kind_ == Kind::Live ? 1 : 3;
    }
    live_.setVisible(form <= 1);
    ready_.setVisible(form == 2);
    rise_.setVisible(form == 3);
    if (form <= 1) {
        theme::setVisible(liveArrow_, form == 1);
        setText(liveL_, buf);
        setTextColor(liveL_, col);
        if (form == 1)
            setIcon(liveArrow_, warming(vm) ? Icon::Up : Icon::Down, HONEY);
        live_.layout(CENTER, TEMP_TOP_Y);
        return live_.width();
    }
    if (form == 2) {
        ready_.update(buf);
        return ready_.width();
    }
    rise_.update(vm.boiler.currentTemp, setTarget(vm), warming(vm));
    return rise_.width();
}

void TempTop::setVisible(bool v) {
    if (!v) {
        rise_.setVisible(false);
        ready_.setVisible(false);
        live_.setVisible(false);
    }
}

// ---------------------------------------------------------------- Hero
void Hero::create(lv_obj_t *parent, const lv_font_t *font, lv_coord_t baseline) {
    font_ = font;
    y_ = baseline;
    digits_ = label(parent, font, CREAM);
    unit_ = label(parent, FONT_UNIT, LATTE);
    ring_ = box(parent);
    const float size = font->line_height > 0 ? (font == FONT_HERO ? 120.0f : font == FONT_CLOCK ? 92.0f : 64.0f) : 120.0f;
    const float r = size * 0.046f;
    setSize(ring_, static_cast<lv_coord_t>(2 * r + 6), static_cast<lv_coord_t>(2 * r + 6));
    lv_obj_set_user_data(ring_, new RingData{CREAM, 1, r});
    lv_obj_add_event_cb(ring_, ringEvent, LV_EVENT_DRAW_MAIN, nullptr);
    lv_obj_add_event_cb(ring_, ringEvent, LV_EVENT_DELETE, nullptr);
    theme::setVisible(unit_, false);
    theme::setVisible(ring_, false);
}

void Hero::set(const char *text, Suffix suffix, const char *unit, lv_color_t color) {
    const bool changed = strcmp(lv_label_get_text(digits_), text) != 0 || suffix != suffix_ ||
                         strcmp(lv_label_get_text(unit_), unit) != 0;
    setText(digits_, text);
    setTextColor(digits_, color);
    auto *rd = static_cast<RingData *>(lv_obj_get_user_data(ring_));
    if (lv_color_to32(rd->color) != lv_color_to32(color)) {
        rd->color = color;
        lv_obj_invalidate(ring_);
    }
    setText(unit_, unit);
    suffix_ = suffix;
    theme::setVisible(unit_, suffix == Suffix::Unit);
    theme::setVisible(ring_, suffix == Suffix::Degree);
    if (changed)
        layout();
}

void Hero::place(lv_coord_t cx, lv_coord_t baseline) {
    cx_ = cx;
    y_ = baseline;
    layout();
}

void Hero::layout() {
    const float size = font_ == FONT_HERO ? 120.0f : font_ == FONT_CLOCK ? 92.0f : 64.0f;
    const float w = textWidth(font_, lv_label_get_text(digits_));
    float x0 = cx_ - w / 2;
    if (suffix_ == Suffix::Unit) {
        const char *u = lv_label_get_text(unit_);
        const float uw = textWidth(FONT_UNIT, u), gap = 0.08f * size;
        x0 = cx_ - (w + gap + uw) / 2;
        const bool desc = strpbrk(u, "gjpqy") != nullptr;
        placeBaselineLeft(unit_, static_cast<lv_coord_t>(lroundf(x0 + w + gap)),
                          static_cast<lv_coord_t>(lroundf(y_ - (desc ? 28 * 0.24f : 0))));
    }
    placeBaselineLeft(digits_, static_cast<lv_coord_t>(lroundf(x0)), y_);
    if (suffix_ == Suffix::Degree) {
        const float r = size * 0.046f;
        const float rcx = x0 + w + size * 0.035f + r, rcy = y_ - size * 0.655f;
        setPos(ring_, static_cast<lv_coord_t>(lroundf(rcx - lv_obj_get_width(ring_) / 2.0f)),
                       static_cast<lv_coord_t>(lroundf(rcy - lv_obj_get_height(ring_) / 2.0f)));
    }
}

void Hero::setOpa(float k) {
    opa_ = k;
    theme::setOpa(digits_, opa(k));
    theme::setOpa(unit_, opa(k));
    auto *rd = static_cast<RingData *>(lv_obj_get_user_data(ring_));
    if (fabsf(rd->opa - k) > 0.003f) {
        rd->opa = k;
        lv_obj_invalidate(ring_);
    }
}

void Hero::setVisible(bool v) {
    theme::setVisible(digits_, v);
    theme::setVisible(unit_, v && suffix_ == Suffix::Unit);
    theme::setVisible(ring_, v && suffix_ == Suffix::Degree);
}

// ---------------------------------------------------------------- BoilerHero
void BoilerHero::create(lv_obj_t *parent) {
    hero_.create(parent);
    target_.create(parent);
    ready_.create(parent, FONT_N20, LINE_Y);
}

void BoilerHero::update(const ViewModel &vm) {
    char buf[12];
    const bool ready = readyNow(vm);
    hero_.setVisible(true);
    if (ready) {
        hero_.set(deg(buf, sizeof buf, setTarget(vm)), Hero::Suffix::Degree);
        hero_.setOpa(0.55f + 0.45f * appear(vm.local.readyAgeMs, 600));
        ready_.update("Ready");
        ready_.setOpa(opa(appear(vm.local.readyAgeMs, 500)));
    } else {
        hero_.set(deg(buf, sizeof buf, vm.boiler.currentTemp), Hero::Suffix::Degree);
        hero_.setOpa(0.55f);
        target_.update(setTarget(vm), !cooling(vm));
    }
    ready_.setVisible(ready);
    target_.setVisible(!ready);
}

void BoilerHero::setVisible(bool v) {
    hero_.setVisible(v);
    if (!v) {
        target_.setVisible(false);
        ready_.setVisible(false);
    }
}

// ---------------------------------------------------------------- handle, sides
lv_obj_t *handle(lv_obj_t *parent) {
    lv_obj_t *line = box(parent);
    setPos(line, 226, HANDLE_Y - 1);
    setSize(line, 28, 2);
    lv_obj_set_style_radius(line, 1, LV_PART_MAIN);
    lv_obj_set_style_bg_color(line, CREAM, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(line, opa(0.45f), LV_PART_MAIN);
    return line;
}

void Sides::create(lv_obj_t *parent, Icon l, Icon r, Action al, Action ar, float o) {
    leftHit = hit(parent, SIDE_LX - 30, SIDE_Y - 30, 60, 60, al, LV_RADIUS_CIRCLE, 14);
    rightHit = hit(parent, SIDE_RX - 30, SIDE_Y - 30, 60, 60, ar, LV_RADIUS_CIRCLE, 14);
    left = iconObj(parent, l, 26, LATTE, 1.6f, opa(o));
    right = iconObj(parent, r, 26, LATTE, 1.6f, opa(o));
    placeIcon(left, SIDE_LX, SIDE_Y);
    placeIcon(right, SIDE_RX, SIDE_Y);
}

void Sides::setVisible(bool v) {
    theme::setVisible(left, v);
    theme::setVisible(right, v);
    theme::setVisible(leftHit, v);
    theme::setVisible(rightHit, v);
}

} // namespace anita::parts
