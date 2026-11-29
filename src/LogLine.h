// Format of the testing log: one record per line, "SXL " followed by a JSON
// object. No game headers, so the format can be tested on any compiler.
// tests/check_log.py reads these; keep the two in step.
#pragma once

#include <cstdio>
#include <sstream>
#include <string>

// Stable names in StatsEnumerated order. The game's own names are for display.
static const char* const SXL_STAT_NAMES[] = {
    "none", "strength", "melee_attack", "labouring", "science", "engineering",
    "robotics", "smithing_weapon", "smithing_armour", "medic", "thieving", "turrets",
    "farming", "cooking", "hivemedic", "vet", "stealth", "athletics", "dexterity",
    "melee_defence", "weapons", "toughness", "assassination", "swimming", "perception",
    "katanas", "sabres", "hackers", "heavy_weapons", "blunt", "martial_arts",
    "mass_combat", "dodge", "survival", "polearms", "crossbows", "precision_shooting",
    "lockpicking", "smithing_bow"
};
static const int SXL_STAT_COUNT = sizeof(SXL_STAT_NAMES) / sizeof(SXL_STAT_NAMES[0]);

inline const char* statName(int stat)
{
    return stat >= 0 && stat < SXL_STAT_COUNT ? SXL_STAT_NAMES[stat] : "unknown";
}

inline std::string jsonString(const std::string& text)
{
    std::string out("\"");
    for (size_t i = 0; i < text.size(); ++i)
    {
        unsigned char c = static_cast<unsigned char>(text[i]);
        if (c == '"' || c == '\\')
            out += '\\';
        if (c < 0x20)
        {
            char escape[8];
            std::sprintf(escape, "\\u%04x", c);
            out += escape;
        }
        else
            out += text[i];
    }
    return out + "\"";
}

// One XP call that changed one stat. before is also our side of the cap.
struct XpRecord
{
    std::string who;
    std::string partner;  // empty if the call was not treated as sparring
    const char* source;   // hooked function
    int stat;
    int against;          // partner's stat behind the cap
    bool partnerUnarmed;
    bool on;              // the limit switch for this stat
    float ratio, maxSkill;
    float before, game, kept; // game is where the stat would have gone unlimited
    float theirs, cap;
};

// The partner fields are only written for sparring calls.
inline std::string formatCall(const XpRecord& r)
{
    std::ostringstream out;
    out.precision(9); // enough to recover a float exactly
    out << "SXL {\"type\":\"call\",\"fn\":" << jsonString(r.source)
        << ",\"char\":" << jsonString(r.who)
        << ",\"stat\":\"" << statName(r.stat) << "\""
        << ",\"before\":" << r.before << ",\"game\":" << r.game << ",\"kept\":" << r.kept
        << ",\"on\":" << (r.on ? "true" : "false")
        << ",\"ratio\":" << r.ratio << ",\"max\":" << r.maxSkill;
    if (r.partner.empty())
        out << ",\"partner\":null";
    else
        out << ",\"partner\":" << jsonString(r.partner)
            << ",\"against\":\"" << statName(r.against) << "\""
            << ",\"unarmed\":" << (r.partnerUnarmed ? "true" : "false")
            << ",\"theirs\":" << r.theirs << ",\"cap\":" << r.cap;
    out << "}";
    return out.str();
}

// The settings in force for the call records that follow.
inline std::string formatSettings(bool limitAttributes, bool limitCombat, bool limitWeapons,
    float ratio, float maxSkill, bool logChanges)
{
    std::ostringstream out;
    out.precision(9);
    out << std::boolalpha << "SXL {\"type\":\"settings\",\"limitAttributes\":" << limitAttributes
        << ",\"limitCombat\":" << limitCombat << ",\"limitWeapons\":" << limitWeapons
        << ",\"ratio\":" << ratio << ",\"max\":" << maxSkill
        << ",\"logChanges\":" << logChanges << "}";
    return out.str();
}

// A stat moved by more or less than the hooked calls account for.
inline std::string formatUnhooked(const std::string& who, int stat, double change)
{
    std::ostringstream out;
    out.precision(9);
    out << "SXL {\"type\":\"unhooked\",\"char\":" << jsonString(who)
        << ",\"stat\":\"" << statName(stat) << "\",\"change\":" << change << "}";
    return out.str();
}
