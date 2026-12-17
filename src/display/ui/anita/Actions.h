// What every control of the v3 panel does (docs/design/v2/spec.md v3.4 and the prototype's act()). Machine actions
// go through the Controller exactly as the EEZ UI did (ui/default/eez/actions.cpp); the rest only changes the UI.
#pragma once

#include <cstdint>

namespace anita::actions {

// Power and navigation
void powerOn();      // the woken clock's glass power disc: the machine turns on in Brew mode, the menu opens heating
void powerOff();     // a 2 s hold anywhere (AnitaUI::trackHold, round 13): standby, straight to the always-on clock
void wake();         // a touch on the always-on clock
void menu();         // the handle (or a swipe) on a mode screen: back to the menu, the mode stays
void modeBrew();     // the menu's circles: switch the machine's mode and open its screen
void modeSteam();
void modeWater();
void openModeScreen(); // a swipe on the menu: the current mode's screen
void grindScreen();
void infoScreen();
void settingsScreen(); // the menu's gear
void settingsBack();   // the handle or a swipe up or down: back to the menu
// Settings pages (SettingsScreen): step a value by dir (-1, +1) or flip a toggle (0).
// WebApp (round 13) is the last page, the web app's QR code: nothing to change there.
enum class Setting : uint8_t { Rotation, Brightness, AlwaysOn, Clock, AutoOff, WebApp, Count };
void settingChange(Setting s, int dir);
void infoBack();     // Info returns to where it was opened (the clock while the machine is off)
void profilesScreen(); // tap on the profile name
void profilesBack();
void welcomeContinue();

// Status row
void wifiTap();      // off: reconnect; on or setup: Info (never on the machine-off screens)
void scaleTap();     // not connected: search; connected: battery
void updateTap();    // Info (never on the machine-off screens)
void nextWarning();  // the top line's warning: shows the next one

// Brew
void brewStart();    // Brew's Start beside Flush: any temperature, no confirmation
void hint();         // the glass disc while not ready: "Ready at 93°"
void brewStop();     // the glass Stop disc
void finishShot();   // Done: a swipe or the menu
void doneAgain();    // Done: Start beside Flush, as on Brew: the next shot starts here, the screen starts over
void doneMenu();     // Done: the handle, back to the menu (the mode stays Brew)
void flushFromMenu(); // the menu's shower head
void flushToCool();  // Flush beside Start on Brew and on Done (back to Brew afterwards)
void tare();         // tap on the live weight
void setDose();      // Smart Dose: tap on the live weight while a dose is ready
void previousProfile(); // ‹ and a swipe right on Brew
void nextProfile();
void adjust();       // tap on "36 g": Adjust
void adjustSave();   // the check: saves into the profile, "Saved"
void adjustBack();   // the handle: drops the changes, "Not saved"
void adjustField(int field); // 0 temp, 1 dose, 2 yield (or time without a scale), 3 time
void adjustLower();
void adjustRaise();
void warningBack();  // the brew-anyway question: back
void warningIgnore(); // brew anyway

// Steam / water / grind
void steamStop();    // Steam: the Stop disc, back to Brew mode (the boiler cools to the shot temperature) and the menu
void steamTempLower();
void steamTempRaise();
void simpleProcessToggle(); // pour / stop, dual boiler steam heater
void grindTargetLower();
void grindTargetRaise();
void grindToggle();
void grindMode(bool byWeight);

// Profile picker
void profileLoad();
void pickerPrevious();
void pickerNext();

// Problems
void restart();

} // namespace anita::actions
