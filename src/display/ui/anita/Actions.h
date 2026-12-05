// What every control of the panel does. Ported one to one from the EEZ glue (ui/default/eez/actions.cpp) so the
// machine behaves exactly as before; only the screen ids changed. Bind with anita::onClick(obj, actions::x).
#pragma once

namespace anita::actions {

// Navigation
void wakeup();       // Standby touch: Brew screen + MODE_BREW (only when connected and ready)
void menu();         // open the Menu (deactivates and returns to MODE_BREW like the old menu icon)
void brewScreen();   // Menu > Brew
void steamScreen();  // Menu > Steam
void waterScreen();  // Menu > Water
void grindScreen();  // Menu > Grind
void infoScreen();   // Menu > Info
void profilesScreen(); // Menu > Profiles / tap on the profile name (onProfileSwitch)
void standby();      // power control
void welcomeContinue();

// Brew
void brewStart();    // play
void brewCancel();   // stop / done check: deactivate + clear (back to Brew)
void flush();        // long press: flush; with the 0 s ("Hold") setting it runs until the finger lifts
void flushTap();     // tap: flush for the configured duration; "Hold" runs until Stop (at most 60 s)
void tare();         // "Tare": was the long press on the mode switch
void setDose();      // Smart Dose glyph
void adjust();       // enter adjust mode
void adjustAccept(); // leave adjust mode, use for this shot
void profileSave();
void profileSaveAsNew();
void brewTempLower();
void brewTempRaise();
void brewTargetLower(); // weight or time, whichever the profile stops by
void brewTargetRaise();
void targetToggle();    // "Stop by weight" / "by time" (onTargetToggle), also grind mode
void volumetricDelete(); // drop the weight target from the profile ("by time")
void warningBack();     // confirm overlay: Back
void warningIgnore();   // confirm overlay: Brew anyway

// Steam / water / grind
void steamTempLower();
void steamTempRaise();
void simpleProcessToggle(); // Start steam / Pour / Stop
void grindTargetLower();
void grindTargetRaise();
void grindToggle();
void grindMode(bool byWeight); // "By weight" / "by time" words: toggles the target only when it differs

// Profile picker
void profileLoad(); // select the previewed profile and return to Brew
void previousProfile();
void nextProfile();
void profileDetailToggle(); // curve <-> SD image

// Fault screen
void restart();

} // namespace anita::actions
