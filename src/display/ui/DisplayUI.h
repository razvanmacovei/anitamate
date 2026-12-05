// Selects the touch UI implementation for the panel builds.
//
// Default: AnitaUI, the hand-written "Manometer" UI in src/display/ui/anita/.
// -DANITA_LEGACY_UI: the EEZ-generated DefaultUI in src/display/ui/default/ (envs display-legacy-ui and
// display-sim-legacy-ui in platformio.ini, which also swap the source filter and the LVGL fonts).
#pragma once

#ifdef ANITA_LEGACY_UI
#include <display/ui/default/DefaultUI.h>
using DisplayUI = DefaultUI;
#else
#include <display/ui/anita/AnitaUI.h>
using DisplayUI = AnitaUI;
#endif
