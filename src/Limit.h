// Pure limit math, no game headers, so it can be tested on any compiler.
#pragma once

// A stat's cap for one spar: a ratio of the higher of our unmodified value and
// the partner's opposing one, never above the game's maximum skill.
inline float sparCap(float mine, float theirs, float ratio, float maxSkill)
{
    float cap = (mine > theirs ? mine : theirs) * ratio;
    return cap < maxSkill ? cap : maxSkill;
}

// Returns the value a stat should have after an XP award moved it from
// oldValue to newValue. The gain is scaled by (cap - oldValue) / cap and stops
// at the cap. A stat is never lowered below oldValue, and losses pass through.
inline float limitStat(float oldValue, float newValue, float cap)
{
    if (newValue <= oldValue)
        return newValue;
    if (cap <= 0 || oldValue >= cap)
        return oldValue;
    float result = oldValue + (newValue - oldValue) * ((cap - oldValue) / cap);
    return result < cap ? result : cap;
}
