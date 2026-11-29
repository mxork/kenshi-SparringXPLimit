// The stats the limit covers, grouped as on the character stats panel. Nothing
// else is limited or logged; in particular ranged stats are left alone, so a
// stray bolt hitting another player character costs no ranged XP.
#pragma once

#include <kenshi/Enums.h>

inline bool isAttribute(StatsEnumerated stat)
{
    return stat == STAT_STRENGTH || stat == STAT_DEXTERITY || stat == STAT_TOUGHNESS;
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

inline bool isCovered(StatsEnumerated stat)
{
    return isAttribute(stat) || isCombatSkill(stat) || isWeaponSkill(stat);
}
