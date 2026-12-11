#include "Screen.h"


namespace anita {

const char *screenName(ScreenId id) {
    switch (id) {
    case ScreenId::Standby:
        return "standby";
    case ScreenId::Menu:
        return "menu";
    case ScreenId::Brew:
        return "brew";
    case ScreenId::Status:
        return "status";
    case ScreenId::Steam:
        return "steam";
    case ScreenId::Water:
        return "water";
    case ScreenId::Grind:
        return "grind";
    case ScreenId::Info:
        return "info";
    case ScreenId::Settings:
        return "settings";
    case ScreenId::Profiles:
        return "profiles";
    case ScreenId::Welcome:
        return "welcome";
    case ScreenId::Error:
        return "error";
    default:
        return "?";
    }
}

std::unique_ptr<Screen> makeScreen(ScreenId id) {
    switch (id) {
    case ScreenId::Standby:
        return makeStandbyScreen();
    case ScreenId::Menu:
        return makeMenuScreen();
    case ScreenId::Brew:
        return makeBrewScreen();
    case ScreenId::Status:
        return makeStatusScreen();
    case ScreenId::Steam:
        return makeSteamScreen();
    case ScreenId::Water:
        return makeWaterScreen();
    case ScreenId::Grind:
        return makeGrindScreen();
    case ScreenId::Info:
        return makeInfoScreen();
    case ScreenId::Settings:
        return makeSettingsScreen();
    case ScreenId::Profiles:
        return makeProfilesScreen();
    case ScreenId::Welcome:
        return makeWelcomeScreen();
    case ScreenId::Error:
        return makeErrorScreen();
    default:
        return makeStandbyScreen();
    }
}

} // namespace anita
