#pragma once

struct Settings
{
    // the groups follow the character stats panel
    bool limitAttributes; // strength, dexterity, toughness
    bool limitCombat;     // melee attack, melee defence, dodge, martial arts
    bool limitWeapons;    // weapon skills
    bool limitRanged;     // crossbows, turrets
    int capRatioPercent; // 0..200, of the higher of own and opposing unmodified skill
    float maxSkill;      // the cap never exceeds this; vanilla's maximum is 101
    bool logChanges;
};

extern Settings g_settings;

void loadSettings();
void saveSettings();
