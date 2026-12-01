// KenshiExtensionPlugin, if it is installed.
#pragma once

// Reads its settings now, and again each time a save is loaded.
void installKep();

// Whether it lets characters dodge bolts (its Combat Expansion option), as of
// the last read.
bool kepRangedDodge();
