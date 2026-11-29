#pragma once

struct Settings
{
    bool enabled;
    int capRatioPercent; // 0..200, of the higher partner's unmodified stat
    float maxSkill;      // the cap never exceeds this; vanilla's maximum is 101
    bool logChanges;
};

extern Settings g_settings;

void loadSettings();
void saveSettings();
