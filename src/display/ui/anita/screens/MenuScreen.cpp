// Menu (spec 4.2, screen-02-menu.png): an index on a vertical scale and the power control.
//
// Functions of the old EEZ MenuScreenNew and where they went:
//   Brew / Steam / Water / Grind buttons   -> rows, same actions as action_on_{brew,steam,water,grind}_screen
//   Water hidden on dual boilers           -> setRowVisible(rowWater, !dualBoiler)
//   Grind hidden unless grind is available -> setRowVisible(rowGrind, grindAvailable)
//   Settings button and info icon          -> "Info" row (action_on_info_screen)
//   Standby button                         -> power control (action_on_standby)
//   warnings widget                        -> status slot (warnings only; system glyphs are Standby/Info only)
// New in this design: the "Profiles" row (onProfileSwitch) and the current mode marked with the rust index.
#include "ScreenKit.h"

namespace anita {

namespace {

constexpr lv_coord_t LINE_X = 158;
// The visible rows are centred on y 236: 5 rows start at 116 and 6 rows at 86 (spec 4.2).
constexpr lv_coord_t LIST_CENTER_Y = 236;
constexpr lv_coord_t POWER_CX = 240;
constexpr lv_coord_t POWER_CY = 424;

class MenuScreen : public Screen {
  public:
    void create(lv_obj_t *root, const ViewModel &vm) override {
        status.create(root, nullptr, 24);
        list.create(root, LINE_X, 116, theme::ROW_PITCH);
        rowBrew = list.addRow("Brew", actions::brewScreen);
        rowSteam = list.addRow("Steam", actions::steamScreen);
        rowWater = list.addRow("Water", actions::waterScreen);
        rowGrind = list.addRow("Grind", actions::grindScreen);
        rowProfiles = list.addRow("Profiles", actions::profilesScreen);
        rowInfo = list.addRow("Info", actions::infoScreen);
        power.create(root, ActionCircle::Kind::Small, POWER_CX, POWER_CY, Glyph::Power, nullptr, actions::standby);
    }

    void update(const ViewModel &vm) override {
        status.update(vm, false);

        const bool water = !vm.system.dualBoiler;
        const bool grind = vm.system.grindAvailable;
        const int key = (water ? 1 : 0) | (grind ? 2 : 0);
        if (key != layoutKey) {
            layoutKey = key;
            list.setRowVisible(rowWater, water);
            list.setRowVisible(rowGrind, grind);
            list.centerOn(LIST_CENTER_Y);
            fitLastRow();
        }
        list.setSelected(currentRow(water, grind));
    }

  private:
    // The current mode is the screen the menu was opened from (Brew by default, also after Status/Standby).
    int currentRow(bool water, bool grind) const {
        const ScreenId from = ctx_ != nullptr ? ctx_->previous : ScreenId::Brew;
        switch (from) {
        case ScreenId::Steam:
            return rowSteam;
        case ScreenId::Water:
            return water ? rowWater : rowBrew;
        case ScreenId::Grind:
            return grind ? rowGrind : rowBrew;
        case ScreenId::Profiles:
            return rowProfiles;
        case ScreenId::Info:
            return rowInfo;
        default:
            return rowBrew;
        }
    }

    // With 5 or 6 rows the last row's 60 px hit object reaches into the power control's 88 px hit area
    // (y 380 to 468). Split the overlap halfway between the two centres (never inside the power circle) and
    // give the overlap above the split to the row, so a tap on the lower half of "Info" never means standby.
    void fitLastRow() {
        lv_obj_t *hit = list.rowObj(rowInfo);
        if (hit == nullptr)
            return;
        const int n = list.visibleCount();
        const lv_coord_t pitch = theme::ROW_PITCH;
        const lv_coord_t lastCy = LIST_CENTER_Y - (n - 1) * pitch / 2 + (n - 1) * pitch;
        const lv_coord_t top = lastCy - pitch / 2;
        const lv_coord_t powerHitTop = POWER_CY - theme::SMALL_D / 2 - theme::SMALL_EXT;
        const lv_coord_t split = LV_MIN((lastCy + POWER_CY) / 2, POWER_CY - theme::SMALL_D / 2);
        const lv_coord_t bottom = LV_MIN(lastCy + pitch / 2, split);
        lv_obj_set_height(hit, bottom - top);
        if (bottom > powerHitTop)
            lv_obj_move_foreground(hit); // later siblings win the hit test; the row object draws nothing
    }

    StatusSlot status;
    ListMenu list;
    ActionCircle power;
    int rowBrew = 0, rowSteam = 0, rowWater = 0, rowGrind = 0, rowProfiles = 0, rowInfo = 0;
    int layoutKey = -1;
};

} // namespace

std::unique_ptr<Screen> makeMenuScreen() { return std::unique_ptr<Screen>(new MenuScreen()); }

} // namespace anita
