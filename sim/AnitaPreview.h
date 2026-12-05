// Simulator only: deterministic screen states for the Anita UI (`--screen <state>`), see sim/README.md.
#pragma once

#ifndef ANITA_LEGACY_UI
class AnitaUI;

namespace anita_preview {

// Freezes the UI on the named state. Returns false for an unknown name.
bool apply(AnitaUI *ui, const char *state);
// Prints the known state names, one per line.
void list();

} // namespace anita_preview
#endif
