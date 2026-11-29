// Testing log. Collects stat changes and writes a summary every few seconds,
// so nobody has to note values by hand.
#pragma once

#include <kenshi/Character.h>
#include <kenshi/Enums.h>

// One hooked XP call moved a player character's stat from before to kept;
// the game on its own would have moved it to game. partner is NULL if the
// call was not treated as sparring.
void recordXpCall(Character* who, Character* partner, const char* source,
    StatsEnumerated stat, float before, float game, float kept, float cap);

void installStatLog();
