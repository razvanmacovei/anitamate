// Everything a screen file needs: tokens, widgets, actions and the Screen interface.
#pragma once

#include "../Actions.h"
#include "../ShotRecorder.h"
#include "../ViewModel.h"
#include "../theme.h"
#include "../widgets/ActionCircle.h"
#include "../widgets/Glyphs.h"
#include "../widgets/ListMenu.h"
#include "../widgets/Logo.h"
#include "../widgets/Numeral.h"
#include "../widgets/Ruler.h"
#include "../widgets/ShotChart.h"
#include "../widgets/SideArcs.h"
#include "../widgets/StatusSlot.h"
#include "../widgets/TextLink.h"
#include "Screen.h"
#include <cmath>
#include <cstdio>

namespace anita {

// Formats a float with a fixed number of decimals into buf ("%.1f" etc.), returns buf.
inline const char *fmtNum(char *buf, size_t len, float value, int decimals) {
    snprintf(buf, len, "%.*f", decimals, static_cast<double>(value));
    return buf;
}

} // namespace anita
