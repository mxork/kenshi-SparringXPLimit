// Testing log. Writes a line for every XP call that changes a player stat, and
// for any change to a covered stat that the hooks do not explain. Format in LogLine.h.
#pragma once

#include "LogLine.h"

#include <kenshi/Character.h>

// Queue the current settings, so later calls can be checked against them. Call
// after any change; written when logging is on or has just been turned off.
void recordSettings();

// May be called from any thread; the line is written from the main loop.
void recordXpCall(const Character* who, const XpRecord& record);

// Queue any other formatted line, from any thread.
void recordLine(const std::string& line);

void installStatLog();
