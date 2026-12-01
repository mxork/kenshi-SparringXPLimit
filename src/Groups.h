// The stats the limit covers, grouped as on the character stats panel. Nothing
// else is limited or logged. Precision shooting is deliberately left out.
#pragma once

#include <kenshi/Enums.h>

inline bool isAttribute(StatsEnumerated stat)
{
    return stat == STAT_STRENGTH || stat == STAT_DEXTERITY || stat == STAT_TOUGHNESS
        || stat == STAT_PERCEPTION;
}

inline bool isCombatSkill(StatsEnumerated stat)
{
    return stat == STAT_MELEE_ATTACK || stat == STAT_MELEE_DEFENCE || stat == STAT_DODGE
        || stat == STAT_MARTIALARTS;
}

inline bool isWeaponSkill(StatsEnumerated stat)
{
    return stat == STAT_KATANAS || stat == STAT_SABRES || stat == STAT_HACKERS
        || stat == STAT_HEAVYWEAPONS || stat == STAT_BLUNT || stat == STAT_POLEARMS
        || stat == STAT_WEAPONS;
}

inline bool isRangedSkill(StatsEnumerated stat)
{
    return stat == STAT_CROSSBOWS || stat == STAT_TURRETS;
}

inline bool isCovered(StatsEnumerated stat)
{
    return isAttribute(stat) || isCombatSkill(stat) || isWeaponSkill(stat)
        || isRangedSkill(stat);
}
