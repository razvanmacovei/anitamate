#include "StatusSlot.h"

#include "../theme.h"

namespace anita {

namespace {
constexpr lv_coord_t ICON = 24;
constexpr lv_coord_t GAP = 16;
// The slot object is its own hit area: 16 px above the glyphs and 8 below (y 8 to 56 for the slot at 24), at
// least 88 px wide. It ends at y 56, where the title rows' hit areas (Brew profile name, Menu rows) begin, so a
// tap there never lands on the slot. No ext_click_area: that would reach symmetrically into those rows.
constexpr lv_coord_t HIT_ABOVE = 16;
constexpr lv_coord_t HIT_BELOW = 8;
constexpr lv_coord_t HIT_MIN_W = 88;
constexpr lv_coord_t HIT_PAD_X = 16;
} // namespace

Glyph StatusSlot::glyphFor(Warning warning) {
    switch (warning) {
    case Warning::Water:
        return Glyph::Water;
    case Warning::Flush:
        return Glyph::Flush;
    case Warning::Switch:
        return Glyph::Switch;
    case Warning::ScaleConnected:
        return Glyph::ScaleOff;
    case Warning::ScaleBattery:
        return Glyph::Battery;
    case Warning::Temperature:
        return Glyph::Thermometer;
    case Warning::Clean:
        return Glyph::Clean;
    default:
        return Glyph::Alert;
    }
}

void StatusSlot::create(lv_obj_t *parent, Action onTap, lv_coord_t top) {
    top_ = top;
    box_ = theme::box(parent);
    lv_obj_set_height(box_, HIT_ABOVE + ICON + HIT_BELOW);
    lv_obj_set_y(box_, top - HIT_ABOVE);
    if (onTap != nullptr)
        onClick(box_, onTap);
    for (int i = 0; i < MAX_ICONS; i++) {
        icons_[i] = glyphIcon(box_, Glyph::None, ICON, theme::ROAST);
        lv_obj_add_flag(icons_[i], LV_OBJ_FLAG_HIDDEN);
    }
    set(nullptr, nullptr, 0);
}

void StatusSlot::set(const Glyph *glyphs, const lv_color_t *colors, int count) {
    count = LV_MIN(count, MAX_ICONS);
    bool same = count == count_;
    for (int i = 0; same && i < count; i++)
        same = glyphs_[i] == glyphs[i] && lv_color_to32(colors_[i]) == lv_color_to32(colors[i]);
    if (same)
        return;
    count_ = count;
    const lv_coord_t iconsW = count > 0 ? count * ICON + (count - 1) * GAP : 0;
    const lv_coord_t width = LV_MAX(HIT_MIN_W, iconsW + 2 * HIT_PAD_X);
    lv_obj_set_width(box_, width);
    lv_obj_set_x(box_, 240 - width / 2);
    for (int i = 0; i < MAX_ICONS; i++) {
        if (i < count) {
            glyphs_[i] = glyphs[i];
            colors_[i] = colors[i];
            setGlyphIcon(icons_[i], glyphs[i], colors[i]);
            lv_obj_set_pos(icons_[i], (width - iconsW) / 2 + i * (ICON + GAP), HIT_ABOVE);
        }
        theme::setVisible(icons_[i], i < count);
    }
    theme::setVisible(box_, count > 0);
}

void StatusSlot::update(const ViewModel &vm, bool withSystem) {
    Glyph glyphs[MAX_ICONS];
    lv_color_t colors[MAX_ICONS];
    int n = 0;
    // Order of the old warnings widget: steam switch, scale lost, scale battery, flush, water, temperature, clean.
    static const Warning ORDER[] = {Warning::Switch, Warning::ScaleConnected, Warning::ScaleBattery, Warning::Flush,
                                    Warning::Water,  Warning::Temperature,    Warning::Clean};
    for (Warning w : ORDER) {
        if (!vm.warnings.active(w) || n >= MAX_ICONS)
            continue;
        glyphs[n] = glyphFor(w);
        colors[n] = vm.warnings.isError(w) ? theme::RUST : theme::ROAST;
        n++;
    }
    if (withSystem) {
        if (!vm.system.wifi && !vm.system.apActive && n < MAX_ICONS) {
            glyphs[n] = Glyph::WifiOff;
            colors[n++] = theme::ROAST;
        }
        if (vm.system.updateAvailable && n < MAX_ICONS) {
            glyphs[n] = Glyph::Update;
            colors[n++] = theme::ROAST;
        }
    }
    set(glyphs, colors, n);
}

void StatusSlot::setVisible(bool visible) { theme::setVisible(box_, visible && count_ > 0); }

} // namespace anita
